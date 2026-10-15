import socket

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", 5555))
filled = False
P1adress = None
p2adress = None

while True:
    data, addr = sock.recvfrom(1024)
    text = data.decode("utf-8")
    tag, rest = text.split(" ", 1)
    meep1 = P1adress
    meep2 = p2adress

    if tag == "1":
        x, y, z, yaw, pitch, onOff = map(float, rest.split())
        player1Pos = (f"Position P1: {x} {y} {z} {yaw} {pitch} {onOff}")
        if meep2 is not None: 
            sock.sendto(player1Pos.encode("utf-8"), meep2) 
        print(f"P1 pos: {x} {y} {z}  look: {yaw} {pitch}  torch: {onOff}")

    if tag == "2":
        x, y, z, yaw, pitch, onOff = map(float, rest.split())
        player2Pos = (f"Position P2: {x} {y} {z} {yaw} {pitch} {onOff}")
        if meep1 is not None:
            sock.sendto(player2Pos.encode("utf-8"), meep1) 
        print(f"P2 pos: {x} {y} {z}  look: {yaw} {pitch}  torch: {onOff}")
    elif tag == "JOIN":
        if filled == False:
            P1adress = addr
            breh = "1"
            sock.sendto(breh.encode("utf-8"), addr) 
            filled = True
            print("player 1 connected")
        else:
            p2adress = addr
            breh = "2"
            sock.sendto(breh.encode("utf-8"), addr) 
            print("player 2 connected")



