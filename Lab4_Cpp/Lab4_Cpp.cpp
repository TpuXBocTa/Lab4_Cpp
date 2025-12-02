#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <string>

#pragma comment (lib, "Ws2_32.lib")
#pragma comment (lib, "Mswsock.lib")
#pragma comment (lib, "AdvApi32.lib")

#define CLIENT_1 1
#define CLIENT_2 2
#define CLIENT_3 3
#define CLIENT_INVALID 0xff

struct Data
{
    int client_number;

    union {
        struct
        {
            int sm_network;
            int sm_cxscreen;
            int dc_horzres;
        } c1;
        struct
        {
            int sm_cxedge;
            int sm_cyedge;
            int dc_numcolors;
        } c2;
        struct
        {
            int len;
        } c3;
    };
};

int server_routine()
{
    std::cout << "I am server!" << std::endl;

    WSADATA wsaData;
    int iResult;

    int iSendResult;

    // Initialize Winsock
    iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed with error: %d\n", iResult);
        return 1;
    }

    struct addrinfo hints = { 0 };
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    struct addrinfo* result = NULL;
    iResult = getaddrinfo(NULL, "7000", &hints, &result);
    if (iResult != 0) {
        printf("getaddrinfo failed with error: %d\n", iResult);
        WSACleanup();
        return 1;
    }

    SOCKET ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (ListenSocket == INVALID_SOCKET) {
        printf("socket failed with error: %ld\n", WSAGetLastError());
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }

    // Setup the TCP listening socket
    iResult = bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        printf("bind failed with error: %d\n", WSAGetLastError());
        freeaddrinfo(result);
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }

    freeaddrinfo(result);

    iResult = listen(ListenSocket, SOMAXCONN);
    if (iResult == SOCKET_ERROR) {
        printf("listen failed with error: %d\n", WSAGetLastError());
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }


    bool quit = false;
    while (!quit)
    {
        SOCKET ClientSocket = accept(ListenSocket, NULL, NULL);
        if (ClientSocket == INVALID_SOCKET) {
            printf("accept failed with error: %d\n", WSAGetLastError());
            closesocket(ListenSocket);
            WSACleanup();
            return 1;
        }

        Data data;
        iResult = recv(ClientSocket, (char*)&data, sizeof(Data), 0);
        if (iResult != sizeof(Data)) {
            std::cout << "Client didn't send enough data" << std::endl;
            data.client_number = CLIENT_INVALID;
        }

        switch (data.client_number)
        {
        case CLIENT_1:
            std::cout << "=============================" << std::endl;
            std::cout << "Received a connection from Client 1! Data:" << std::endl;
            std::cout << "SM_NETWORK: " << data.c1.sm_network << std::endl;
            std::cout << "SM_CXSCREEN: " << data.c1.sm_cxscreen << std::endl;
            std::cout << "DC_HORZRES: " << data.c1.dc_horzres << std::endl;
            std::cout << "=============================" << std::endl;
            break;
        case CLIENT_2:
            std::cout << "=============================" << std::endl;
            std::cout << "Received a connection from Client 2! Data:" << std::endl;
            std::cout << "SM_CXEDGE: " << data.c2.sm_cxedge << std::endl;
            std::cout << "SM_CYEDGE: " << data.c2.sm_cyedge << std::endl;
            std::cout << "DC_NUMCOLORS: " << data.c2.dc_numcolors << std::endl;
            std::cout << "=============================" << std::endl;
            break;
        case CLIENT_3:
        {
            int len = data.c3.len;
            char* buffer = (char*)calloc(len + 1, sizeof(char));

            iResult = recv(ClientSocket, buffer, len, 0);
            if (iResult != len) {
                std::cout << "Client didn't send enough data" << std::endl;
                data.client_number = CLIENT_INVALID;
            }
            else
            {
                std::cout << "=============================" << std::endl;
                std::cout << "Received a connection from Client 3! Data length: " << len << ". Data: " << std::endl;
                std::cout << buffer << std::endl;
                std::cout << "=============================" << std::endl;
            }

            if (!strcmp(buffer, "stop"))
            {
                quit = true;
            }

            free(buffer);
        }
        break;
        default:
            std::cout << "Invalid data received!" << std::endl;
            break;
        }

        closesocket(ClientSocket);
    }

    std::cout << "Received a 'stop' command, shutting down the server" << std::endl;

    closesocket(ListenSocket);
    WSACleanup();

    return 0;
}

int client1_routine(SOCKET s)
{
    HWND hwnd = GetConsoleWindow();
    HDC hdc = GetDC(hwnd);

    Data data = { 0 };
    data.client_number = CLIENT_1;
    data.c1.sm_network = GetSystemMetrics(SM_NETWORK);
    data.c1.sm_cxscreen = GetSystemMetrics(SM_CXSCREEN);
    data.c1.dc_horzres = GetDeviceCaps(hdc, HORZRES);

    std::cout << "SM_NETWORK: " << data.c1.sm_network << std::endl;
    std::cout << "SM_CXSCREEN: " << data.c1.sm_cxscreen << std::endl;
    std::cout << "DC_HORZRES: " << data.c1.dc_horzres << std::endl;

    int iResult = send(s, (const char*)&data, sizeof(Data), 0);
    if (iResult == SOCKET_ERROR)
    {
        printf("send failed with error: %d\n", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    printf("Bytes Sent: %ld\n", iResult);

    return 0;
}

int client2_routine(SOCKET s)
{
    HWND hwnd = GetConsoleWindow();
    HDC hdc = GetDC(hwnd);

    Data data = { 0 };
    data.client_number = CLIENT_2;
    data.c2.sm_cxedge = GetSystemMetrics(SM_CXEDGE);
    data.c2.sm_cyedge = GetSystemMetrics(SM_CYEDGE);
    data.c2.dc_numcolors = GetDeviceCaps(hdc, NUMCOLORS);

    std::cout << "SM_CXEDGE: " << data.c2.sm_cxedge << std::endl;
    std::cout << "SM_CYEDGE: " << data.c2.sm_cyedge << std::endl;
    std::cout << "DC_NUMCOLORS: " << data.c2.dc_numcolors << std::endl;

    int iResult = send(s, (const char*)&data, sizeof(Data), 0);
    if (iResult == SOCKET_ERROR) {
        printf("send failed with error: %d\n", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    printf("Bytes Sent: %ld\n", iResult);

    return 0;
}

int client3_routine(SOCKET s)
{
    std::cout << "Insert a message: " << std::endl;
    std::string message;
    std::getline(std::cin, message);

    HWND hwnd = GetConsoleWindow();
    HDC hdc = GetDC(hwnd);

    Data data = { 0 };
    data.client_number = CLIENT_3;
    data.c3.len = message.size();

    int iResult;

    iResult = send(s, (const char*)&data, sizeof(Data), 0);
    if (iResult == SOCKET_ERROR) {
        printf("send failed with error: %d\n", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    iResult = send(s, message.data(), message.size(), 0);
    if (iResult == SOCKET_ERROR) {
        printf("send failed with error: %d\n", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    return 0;
}

int client_routine(int client_number)
{
    std::cout << "I am client #" << client_number << "!" << std::endl;


    WSADATA wsaData;
    SOCKET ConnectSocket = INVALID_SOCKET;
    struct addrinfo* result = NULL, * ptr = NULL, hints;
    int iResult;

    // Initialize Winsock
    iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed with error: %d\n", iResult);
        return 1;
    }

    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    iResult = getaddrinfo("127.0.0.1", "7000", &hints, &result);
    if (iResult != 0) {
        printf("getaddrinfo failed with error: %d\n", iResult);
        WSACleanup();
        return 1;
    }

    for (ptr = result; ptr != NULL; ptr = ptr->ai_next) {
        ConnectSocket = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
        if (ConnectSocket == INVALID_SOCKET) {
            printf("socket failed with error: %ld\n", WSAGetLastError());
            WSACleanup();
            return 1;
        }

        iResult = connect(ConnectSocket, ptr->ai_addr, (int)ptr->ai_addrlen);
        if (iResult == SOCKET_ERROR) {
            closesocket(ConnectSocket);
            ConnectSocket = INVALID_SOCKET;
            continue;
        }
        break;
    }

    freeaddrinfo(result);

    if (ConnectSocket == INVALID_SOCKET) {
        printf("Unable to connect to server!\n");
        WSACleanup();
        return 1;
    }

    switch (client_number)
    {
    case CLIENT_1:
        iResult = client1_routine(ConnectSocket);
        break;
    case CLIENT_2:
        iResult = client2_routine(ConnectSocket);
        break;
    case CLIENT_3:
        iResult = client3_routine(ConnectSocket);
        break;
    }

    if (iResult != 0) {
        printf("Sending message failed\n");
        WSACleanup();
        return 1;
    }

    std::cout << "Message sent!" << std::endl;

    closesocket(ConnectSocket);
    WSACleanup();

    return 0;
}

int main()
{
    std::cout << "Insert 's' to start a server, insert 1-3 to start the corresponding client" << std::endl;

    std::string input;
    std::getline(std::cin, input);

    int result;

    if (input == "s")
    {
        result = server_routine();
    }
    else if (input == "1")
    {
        result = client_routine(CLIENT_1);
    }
    else if (input == "2")
    {
        result = client_routine(CLIENT_2);
    }
    else if (input == "3")
    {
        result = client_routine(CLIENT_3);
    }
    else
    {
        std::cout << "Unknown operation!" << std::endl;
        result = 1;
    }

    if (result)
    {
        std::cout << "An error has occurred. Error code: " << result << std::endl;
    }

    std::cout << "Press any key to exit" << std::endl;
    getchar();

    return result;
}