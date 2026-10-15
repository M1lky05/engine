import socket
import time
import threading

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

x, y, z = 1.0, 2.0, 3.0
x = 0
joinTag = "JOIN"

def listen():
    while True:
        data, addr = sock.recvfrom(1024)
        print(data.decode("utf-8"))

while True:
    weRdy = (f"{joinTag} we in dis")
    sock.sendto(weRdy.encode("utf-8"), ("127.0.0.1", 5555))
    data, addr = sock.recvfrom(1024)
    x = data.decode("utf-8")
    print(x)
    posTag = (x)
    threading.Thread(target=listen, daemon=True).start()
    while True: 
        message = input("3 flaot values")
        message2 = (f"{posTag} {message}")
        sock.sendto(message2.encode("utf-8"), ("127.0.0.1", 5555))
        print(f"Sent: {message2}")