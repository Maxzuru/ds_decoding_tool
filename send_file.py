#!/usr/bin/env python3
import argparse
import socket
import struct

def recv_exact(sock: socket.socket, size: int) -> bytes:
    chunks = []
    remaining = size
    while remaining > 0:
        chunk = sock.recv(remaining)
        if not chunk:
            raise ConnectionError("Socket closed")
        chunks.append(chunk)
        remaining -= len(chunk)
    return b"".join(chunks)

def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("file", help="file to send")
    parser.add_argument("host", help="destination IP")
    parser.add_argument("port", type=int, help="destination TCP port")
    args = parser.parse_args()

    with open(args.file, "rb") as f:
        data = f.read()

    header = struct.pack("!I", len(data))

    with socket.create_connection((args.host, args.port)) as sock:
        sock.sendall(header + data)
        while True:
            try:
                response_len_bytes = recv_exact(sock, 4)
            except ConnectionError:
                break
            response_len = struct.unpack("!I", response_len_bytes)[0]
            response_bytes = recv_exact(sock, response_len)
            print(response_bytes.decode("utf-8", errors="replace"))

if __name__ == "__main__":
    main()
