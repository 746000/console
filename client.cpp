#include <iostream>
#include <winsock2.h>
#include <windows.h>
#include <string>
#include <thread>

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

bool running = true;

void ReceiveMessages(SOCKET socket) {
    char buffer[4096];
    while (running) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(socket, buffer, sizeof(buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            std::cout << UTF8ToCP866("\nСоединение с сервером потеряно\n");
            running = false;
            break;
        }
        
        std::cout << UTF8ToCP866(buffer) << std::endl;
        std::cout << UTF8ToCP866("Вы: ");
    }
}

int main() {
    SetupConsole();
    
    std::cout << UTF8ToCP866("=== Чат-клиент ===\n");
    std::cout << UTF8ToCP866("Введите IP сервера (Enter для localhost): ");
    
    std::string server_ip;
    std::getline(std::cin, server_ip);
    
    if (server_ip.empty()) {
        server_ip = "127.0.0.1";
    }
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << UTF8ToCP866("Ошибка инициализации Winsock\n");
        return 1;
    }
    
    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == INVALID_SOCKET) {
        std::cout << UTF8ToCP866("Ошибка создания сокета\n");
        WSACleanup();
        return 1;
    }
    
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8888);
    server_addr.sin_addr.s_addr = inet_addr(server_ip.c_str());
    
    std::cout << UTF8ToCP866("Подключение к серверу...\n");
    
    if (connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cout << UTF8ToCP866("Ошибка подключения к серверу\n");
        closesocket(client_socket);
        WSACleanup();
        return 1;
    }
    
    std::cout << UTF8ToCP866("Подключено к серверу!\n");
    
    // Запускаем поток для получения сообщений
    std::thread receiver(ReceiveMessages, client_socket);
    
    // Основной цикл отправки сообщений
    std::string message;
    std::cout << UTF8ToCP866("Вы: ");
    
    while (running) {
        std::getline(std::cin, message);
        
        if (!running) break;
        
        if (message.empty()) continue;
        
        if (message == "/exit" || message == "/quit") {
            running = false;
            break;
        }
        
        std::string utf8_message = CP866ToUTF8(message);
        send(client_socket, utf8_message.c_str(), utf8_message.length(), 0);
    }
    
    receiver.join();
    
    closesocket(client_socket);
    WSACleanup();
    
    std::cout << UTF8ToCP866("Чат завершен\n");
    
    return 0;
}