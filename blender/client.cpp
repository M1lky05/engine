#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>
#include "Camera.h"
#include "Input.h"

#pragma comment(lib, "Ws2_32.lib")

SOCKET sock;
sockaddr_in server;
bool sus;
std::string joinTag;
std::string posTag;
float timeLast;
float timeTot;

float px, py, pz, yawNotMe, pitchNotMe, flash;

void listenLoop() {
    char data[1024];
    while (true) {
        sockaddr_in addr;
        int addrLen = sizeof(addr);
        int len = recvfrom(sock, data, sizeof(data) - 1, 0, (sockaddr*)&addr, &addrLen);
        if (len > 0) {
            data[len] = '\0';
            sscanf_s(data, "Position P%*d: %f %f %f %f %f %f", &px, &py, &pz, &yawNotMe, &pitchNotMe, &flash);
            std::cout << "P2 pos: " << px << " " << py << " " << pz << "  look: " << yawNotMe << " " << pitchNotMe << "  torch: " << flash << std::endl;
        }
    }
}
void clientSetup() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(5555);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
    int input;
    bool done = true;
    while (done == true) {
        std::cout << "1 for solo 2 for multiplayer";   
        std::cin >> input;                            
        if (input == 2) {
            joinTag = "JOIN";
            std::string weRdy = joinTag + " we in dis";
            sendto(sock, weRdy.c_str(), (int)weRdy.size(), 0, (sockaddr*)&server, sizeof(server));

            char data[1024];
            sockaddr_in addr;
            int addrLen = sizeof(addr);
            int len = recvfrom(sock, data, sizeof(data) - 1, 0, (sockaddr*)&addr, &addrLen);
            if (len > 0)data[len] = '\0';              
            if (len > 0)sus = true;                    
            std::string x = data;
            std::cout << x << std::endl;
            posTag = x;
            std::thread(listenLoop).detach();          
            done = false;
        }
        else if (input == 1) {                         
            std::cout << "ok";
            done = false;
        }
        else {
            std::cout << "wrong";
        }
    }

}

int client() {
    float time = glfwGetTime();
    timeTot += time - timeLast;
    if (timeTot >= 0.01) {

        if (sus == true) {                         
            std::string message2 = posTag + " " + std::to_string(cameraPos.x) + " " + std::to_string(cameraPos.y) + " " + std::to_string(cameraPos.z) + " " + std::to_string(yaw) + " " + std::to_string(pitch) + " " + std::to_string(flashSend);            sendto(sock, message2.c_str(), (int)message2.size(), 0, (sockaddr*)&server, sizeof(server));
            std::cout << "Sent: " << message2 << std::endl;
        }
        timeTot = 0.0;

    }
    timeLast = time;
    return 0;

}

void clientClose() {                        
    closesocket(sock);
    WSACleanup();
}