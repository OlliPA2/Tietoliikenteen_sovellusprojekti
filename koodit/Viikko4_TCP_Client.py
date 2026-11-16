import socket

def run_client():
    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server_ip = "172.20.241.9"
    server_port = 20000
    group_id = "25"

    client.connect((server_ip, server_port))

    msg = group_id + "\n"
    client.send(msg.encode("utf-8"))

    data = b""
    while True:
        response = client.recv(1024)
        if not response:
            break
        data = data + response

    client.close()
    print("Connection to server closed")

    # Tallennetaan data tiedostoon
    file = open("vastaanotetut_datat.txt", "w", encoding="utf-8")
    file.write(data.decode("utf-8"))
    file.close()

    print("Data tallennettu tiedostoon vastaanotetut_datat.txt")

run_client()