#include <iostream>
#include <winsock2.h>
#include <windows.h>
#include <vector>
#include <algorithm>
#include <string>
#include <thread>
#include <mutex>

#pragma comment(lib, "ws2_32.lib")

// Для поддержки русского языка в консоли
void SetupConsole() {
    SetConsoleOutputCP(866);
    SetConsoleCP(866);
    
    // Для работы с UTF-8 внутри программы
    std::locale::global(std::locale(""));
}

// Преобразование UTF-8 в CP866 для вывода в консоль
std::string UTF8ToCP866(const std::string& utf8_str) {
    if (utf8_str.empty()) return "";
    
    int wchar_len = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, NULL, 0);
    wchar_t* wchar_str = new wchar_t[wchar_len];
    MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, wchar_str, wchar_len);
    
    int cp866_len = WideCharToMultiByte(866, 0, wchar_str, -1, NULL, 0, NULL, NULL);
    char* cp866_str = new char[cp866_len];
    WideCharToMultiByte(866, 0, wchar_str, -1, cp866_str, cp866_len, NULL, NULL);
    
    std::string result(cp866_str);
    delete[] wchar_str;
    delete[] cp866_str;
    
    return result;
}

// Преобразование CP866 в UTF-8 для отправки
std::string CP866ToUTF8(const std::string& cp866_str) {
    if (cp866_str.empty()) return "";
    
    int wchar_len = MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, NULL, 0);
    wchar_t* wchar_str = new wchar_t[wchar_len];
    MultiByteToWideChar(866, 0, cp866_str.c_str(), -1, wchar_str, wchar_len);
    
    int utf8_len = WideCharToMultiByte(CP_UTF8, 0, wchar_str, -1, NULL, 0, NULL, NULL);
    char* utf8_str = new char[utf8_len];
    WideCharToMultiByte(CP_UTF8, 0, wchar_str, -1, utf8_str, utf8_len, NULL, NULL);
    
    std::string result(utf8_str);
    delete[] wchar_str;
    delete[] utf8_str;
    
    return result;
}

std::vector<SOCKET> clients;
std::mutex clients_mutex;

void BroadcastMessage(const std::string& message, SOCKET sender) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (SOCKET client : clients) {
        if (client != sender) {
            send(client, message.c_str(), message.length(), 0);
        }
    }
}

void HandleClient(SOCKET client_socket, int client_id) {
    char buffer[4096];
    std::string welcome_msg = "Вы подключились к чату!\n";
    send(client_socket, welcome_msg.c_str(), welcome_msg.length(), 0);
    
    std::string join_msg = "Клиент #" + std::to_string(client_id) + " присоединился к чату\n";
    std::cout << UTF8ToCP866(join_msg);
    BroadcastMessage(join_msg, client_socket);
    
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            break;
        }
        
        std::string message = "Клиент #" + std::to_string(client_id) + ": " + buffer;
        std::cout << UTF8ToCP866(message);
        BroadcastMessage(message, client_socket);
    }
    
    // Клиент отключился
    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        auto it = std::find(clients.begin(), clients.end(), client_socket);
        if (it != clients.end()) {
            clients.erase(it);
        }
    }
    
    std::string leave_msg = "Клиент #" + std::to_string(client_id) + " покинул чат\n";
    std::cout << UTF8ToCP866(leave_msg);
    BroadcastMessage(leave_msg, client_socket);
    
    closesocket(client_socket);
}

int main() {
    SetupConsole();
    
    std::cout << UTF8ToCP866("=== Чат-сервер ===\n");
    std::cout << UTF8ToCP866("Запуск сервера...\n");
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << UTF8ToCP866("Ошибка инициализации Winsock\n");
        return 1;
    }
    
    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cout << UTF8ToCP866("Ошибка создания сокета\n");
        WSACleanup();
        return 1;
    }
    
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(8888);
    
    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cout << UTF8ToCP866("Ошибка привязки сокета\n");
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }
    
    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        std::cout << UTF8ToCP866("Ошибка прослушивания\n");
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }
    
    std::cout << UTF8ToCP866("Сервер запущен на порту 8888\n");
    std::cout << UTF8ToCP866("Ожидание подключений...\n");
    
    int client_counter = 0;
    
    while (true) {
        SOCKET client_socket = accept(server_socket, NULL, NULL);
        if (client_socket == INVALID_SOCKET) {
            std::cout << UTF8ToCP866("Ошибка принятия подключения\n");
            continue;
        }
        
        client_counter++;
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.push_back(client_socket);
        }
        
        std::thread client_thread(HandleClient, client_socket, client_counter);
        client_thread.detach();
    }
    
    closesocket(server_socket);
    WSACleanup();
    
    return 0;
}