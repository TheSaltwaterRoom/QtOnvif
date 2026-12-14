"""Return two unique ProbeMatches and one duplicate on the loopback interface."""
import os
import socket
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

WSDD = "http://schemas.xmlsoap.org/ws/2005/04/discovery"
WSA = "http://www.w3.org/2005/08/addressing"


def main():
    binary = Path(sys.argv[1]).resolve() / ("example_discovery.exe" if os.name == "nt" else "example_discovery")
    with tempfile.TemporaryDirectory() as tmp, socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as udp:
        udp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        udp.bind(("", 3702))
        group = socket.inet_aton("239.255.255.250") + socket.inet_aton("127.0.0.1")
        udp.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, group)
        udp.settimeout(5)
        config = Path(tmp) / "loop.ini"
        config.write_text("[Network]\nLocalIPv4=127.0.0.1\n")
        with subprocess.Popen([binary, "--config", config], cwd=tmp, stderr=subprocess.PIPE,
                              env=dict(os.environ, QT_FORCE_STDERR_LOGGING="1")) as proc:
            data, address = udp.recvfrom(65535)
            assert address[0] == "127.0.0.1"
            root = ET.fromstring(data)
            assert root.findtext(f".//{{{WSA}}}Action") == WSDD + "/Probe"
            message_id = root.findtext(f".//{{{WSA}}}MessageID")
            for index in (1, 2, 1):
                reply = f"""<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope"
                    xmlns:a="{WSA}" xmlns:d="{WSDD}">
                    <s:Header>
                      <a:MessageID>urn:uuid:reply{index}</a:MessageID>
                      <a:RelatesTo>{message_id}</a:RelatesTo>
                      <a:Action>{WSDD}/ProbeMatches</a:Action>
                    </s:Header>
                    <s:Body><d:ProbeMatches><d:ProbeMatch>
                      <a:EndpointReference><a:Address>urn:uuid:camera{index}</a:Address></a:EndpointReference>
                      <d:XAddrs>http://127.0.0.1/camera{index}</d:XAddrs>
                      <d:MetadataVersion>1</d:MetadataVersion>
                    </d:ProbeMatch></d:ProbeMatches></s:Body></s:Envelope>"""
                udp.sendto(reply.encode(), address)
            log = proc.communicate(timeout=8)[1]
            assert proc.returncode == 0 and b"Devices found: 2" in log, log
            print("WS-Discovery OK")


if __name__ == "__main__":
    main()
