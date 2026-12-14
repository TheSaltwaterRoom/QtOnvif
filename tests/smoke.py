"""Exercise the synchronous examples against a loopback-only ONVIF fixture."""
import hashlib
import os
import re
import secrets
import subprocess
import sys
import tempfile
import threading
import xml.etree.ElementTree as ET
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

DEVICE = "http://www.onvif.org/ver10/device/wsdl"
MEDIA = "http://www.onvif.org/ver10/media/wsdl"
PTZ = "http://www.onvif.org/ver20/ptz/wsdl"
SOAP = "http://www.w3.org/2003/05/soap-envelope"
SCHEMA = "http://www.onvif.org/ver10/schema"
JPEG = bytes.fromhex("ffd8ffd9")  # Marker fixture, not a decodable image.


class Camera(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def send_data(self, body, kind="application/soap+xml"):
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        assert self.path == "/photo?private=hidden"
        self.send_data(JPEG, "image/jpeg")

    def do_POST(self):
        data = self.rfile.read(int(self.headers["Content-Length"]))
        if not self.headers.get("Authorization", "").startswith("Digest "):
            self.send_response(401)
            self.send_header("WWW-Authenticate", 'Digest realm="test", nonce="abc", qop="auth"')
            self.send_header("Content-Length", "0")
            self.end_headers()
            return

        # Check the actual Digest value, not just the Authorization header.
        auth = {key: quoted or token for key, quoted, token in
                re.findall(r'(\w+)=(?:"([^"]*)"|([^, ]+))', self.headers["Authorization"])}

        def md5(value):
            return hashlib.md5(value.encode()).hexdigest()

        first = md5(f"fixture:test:{self.server.password}")
        second = md5("POST:" + self.path)
        expected = md5(f"{first}:abc:{auth['nc']}:{auth['cnonce']}:auth:{second}")
        if auth.get("response") != expected:
            self.send_error(401)
            return

        request = ET.fromstring(data).find(f"{{{SOAP}}}Body")[0]
        ns, op = request.tag[1:].split("}")
        assert self.path == {DEVICE: "/device", MEDIA: "/video", PTZ: "/motor"}[ns]
        self.server.calls.append(op)
        if op in ("GetStreamUri", "GetSnapshotUri"):
            assert request.findtext(f"{{{MEDIA}}}ProfileToken") == "profile-A"
        if op == "GetConfigurationOptions":
            assert request.findtext(f"{{{PTZ}}}ConfigurationToken") == "config-B"
        if op == "GetNode":
            assert request.findtext(f"{{{PTZ}}}NodeToken") == "node-C"

        base = f"http://127.0.0.1:{self.server.server_port}"
        services = [(DEVICE, "/device"), (MEDIA, "/video")]
        if self.server.ptz:
            services.append((PTZ, "/motor"))
        content = {
            "GetServices": "".join(
                f"<m:Service><m:Namespace>{uri}</m:Namespace><m:XAddr>{base}{path}</m:XAddr>"
                "<m:Version><t:Major>2</t:Major><t:Minor>6</t:Minor></m:Version></m:Service>"
                for uri, path in services),
            "GetDeviceInformation": "<m:Manufacturer>Mock</m:Manufacturer><m:Model>A</m:Model>"
                "<m:FirmwareVersion>1</m:FirmwareVersion><m:SerialNumber>B</m:SerialNumber>"
                "<m:HardwareId>C</m:HardwareId>",
            "GetCapabilities": f"<m:Capabilities><t:Media><t:XAddr>{base}/video</t:XAddr>"
                "</t:Media></m:Capabilities>",
            "GetSystemDateAndTime": "<m:SystemDateAndTime><t:DateTimeType>NTP</t:DateTimeType>"
                "<t:DaylightSavings>false</t:DaylightSavings></m:SystemDateAndTime>",
            "GetProfiles": '<m:Profiles token="profile-A"><t:Name>Main</t:Name>'
                '<t:PTZConfiguration token="config-B"><t:Name>PTZ</t:Name>'
                '<t:UseCount>1</t:UseCount><t:NodeToken>node-C</t:NodeToken>'
                '</t:PTZConfiguration></m:Profiles>',
            "GetStreamUri": "<m:MediaUri><t:Uri>rtsp://127.0.0.1/main</t:Uri></m:MediaUri>",
            "GetSnapshotUri": f"<m:MediaUri><t:Uri>{base}/photo?private=hidden</t:Uri></m:MediaUri>",
            "GetConfigurationOptions": "<m:PTZConfigurationOptions><t:Spaces/>"
                "<t:PTZTimeout><t:Min>PT1S</t:Min><t:Max>PT5S</t:Max></t:PTZTimeout>"
                "</m:PTZConfigurationOptions>",
            "GetNode": '<m:PTZNode token="node-C"><t:Name>Motor</t:Name>'
                '<t:SupportedPTZSpaces/><t:MaximumNumberOfPresets>4</t:MaximumNumberOfPresets>'
                '<t:HomeSupported>true</t:HomeSupported></m:PTZNode>',
        }[op]
        self.send_data((f'<s:Envelope xmlns:s="{SOAP}" xmlns:m="{ns}" xmlns:t="{SCHEMA}">'
                        f'<s:Body><m:{op}Response>{content}</m:{op}Response></s:Body>'
                        '</s:Envelope>').encode())


def main():
    binaries = Path(sys.argv[1]).resolve()
    suffix = ".exe" if os.name == "nt" else ""
    with ThreadingHTTPServer(("127.0.0.1", 0), Camera) as server, tempfile.TemporaryDirectory() as tmp:
        server.calls = []
        server.ptz = True
        threading.Thread(target=server.serve_forever, daemon=True).start()
        password = secrets.token_hex(12)
        server.password = password
        config = Path(tmp) / "mock.ini"
        config.write_text(f"[Camera]\nDeviceUrl=http://127.0.0.1:{server.server_port}/device\n"
                          f"Username=fixture\nPassword={password}\n[Network]\nLocalIPv4=127.0.0.1\n")

        def run(name, expected=0):
            result = subprocess.run([binaries / ("example_" + name + suffix), "--config", config],
                                    cwd=tmp, capture_output=True, timeout=15,
                                    env=dict(os.environ, QT_FORCE_STDERR_LOGGING="1"))
            log = result.stderr.decode(errors="replace")
            assert password not in log and "private=hidden" not in log
            assert result.returncode == expected, (name, result.returncode, log)
            print(name, "OK", result.returncode)
            return log

        for name in ("device", "media", "snapshot", "ptz"):
            run(name)
        assert (Path(tmp) / "snapshot_1.jpg").read_bytes() == JPEG
        assert {"GetNode", "GetConfigurationOptions", "GetStreamUri"} <= set(server.calls)
        server.ptz = False
        assert "PTZ service unavailable" in run("ptz", 1)
        server.password = secrets.token_hex(12)
        run("media", 1)
        server.shutdown()


if __name__ == "__main__":
    main()
