#include <iostream>
#include <fstream>
#include <vector>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

struct ListNode { // ListNode модифицировать нельзя
    ListNode* prev = nullptr; // указатель на предыдущий элемент или nullptr
    ListNode* next = nullptr;
    ListNode* rand = nullptr; // указатель на произвольный элемент данного списка, либо `nullptr`
    std::string data; // произвольные пользовательские данные
};

struct Restrictions { // Ограничения
    const size_t MAX_NODES = 1000000;
    const size_t MAX_SYMBOLS_IN_DATA = 1000; 
} restrictions;

// Функция ограничения длины строки по количеству символов в кодировке UTF-8
std::string lengthStrControl(const std::string& str) {
    size_t utf8_symbols_count = 0;
    size_t substr_count = 0;
    for (unsigned char c : str) {
        if ((c & 0xC0) != 0x80) {
            utf8_symbols_count++;
            if (utf8_symbols_count > restrictions.MAX_SYMBOLS_IN_DATA) break;
        }
        substr_count++;
    }
    return str.substr(0, substr_count);
}

// Функция создания списка из файла
ListNode* createList(const std::string& filename) {
    std::ifstream ifs(filename);
    if (!ifs) return nullptr;
    
    ListNode* head = nullptr;
    ListNode* tail = nullptr;
    ListNode* newNode = nullptr;
    size_t sep_pos = 0;
    size_t nodes_count = 0;
    std::vector<ListNode*> nodes_ptr;
    std::vector<int> nodes_rand;
    std::string line;
    int rand = -1;

    while (std::getline(ifs, line)) {
        nodes_count++;
        if (nodes_count > restrictions.MAX_NODES) break;
        sep_pos = line.rfind(';');
        rand = std::stoi(line.substr(sep_pos + 1));
        if (rand >= restrictions.MAX_NODES) rand = -1;
        nodes_rand.push_back(rand);
        newNode = new ListNode;
        nodes_ptr.push_back(newNode);
        newNode->data = lengthStrControl(line.substr(0, sep_pos));
        
        if (!head) {
            head = newNode;
            tail = newNode;
        }
        else {
            tail->next = newNode;
            newNode->prev = tail;
            tail = newNode;
        }
    }

    for (size_t i = 0; i < nodes_rand.size(); ++i) {
        if (nodes_rand[i] == -1) nodes_ptr[i]->rand = nullptr;
        else nodes_ptr[i]->rand = nodes_ptr[nodes_rand[i]];
    }

    return head;
}

// Функция сериализации
void serialize(ListNode* head, const std::string& filename) {
    ListNode* current = head;
    std::vector<ListNode*> nodes_ptr;
    std::vector<ListNode*> nodes_rand_ptr;
    std::vector<std::string*> nodes_data_ptr;
    int32_t node_num = 0;
    size_t string_size = 0;

    while (current) {
        nodes_ptr.push_back(current);
        nodes_rand_ptr.push_back(current->rand);
        nodes_data_ptr.push_back(&current->data);
        current = current->next;
    }

    std::ofstream ofs(filename, std::ios::binary);
    if (ofs.is_open()) {
        for (int i = 0; i < nodes_rand_ptr.size(); ++i) {
            current = nodes_rand_ptr[i];
            if (current == nullptr) node_num = -1;
            else
            {
                for (int k = 0; k < nodes_ptr.size(); ++k) {
                    if (current == nodes_ptr[k])
                    {
                        node_num = k;
                        break;
                    }
                }
            }
            ofs.write(reinterpret_cast<const char*>(&node_num), sizeof(node_num));
            string_size = (*nodes_data_ptr[i]).size();
            ofs.write(reinterpret_cast<const char*>(&string_size), sizeof(string_size));
            ofs.write((*nodes_data_ptr[i]).data(), string_size);
        }
        ofs.close();
    }
}

// Функция десериализации
ListNode* deserialize(const std::string& filename) {
    std::ifstream ifs(filename, std::ios::binary);
    if (!ifs) return nullptr;

    ListNode* head = nullptr;
    ListNode* tail = nullptr;
    std::vector<int32_t> nodes_rand;
    std::vector<ListNode*> nodes_ptr;
    std::string data;
    int32_t node_num = 0;
    size_t string_size = 0;

    while (ifs.read(reinterpret_cast<char*>(&node_num), sizeof(node_num))) {
        nodes_rand.push_back(node_num);
        ListNode* newNode = new ListNode;
        nodes_ptr.push_back(newNode);
        ifs.read(reinterpret_cast<char*>(&string_size), sizeof(string_size));
        newNode->data.resize(string_size);
        ifs.read(&newNode->data[0], string_size);

        if (!head) {
            head = newNode;
            tail = newNode;
        }
        else {
            tail->next = newNode;
            newNode->prev = tail;
            tail = newNode;
        }
    }

    for (int i = 0; i < nodes_rand.size(); ++i) {
        if (nodes_rand[i] == -1) nodes_ptr[i]->rand = nullptr;
        else nodes_ptr[i]->rand = nodes_ptr[nodes_rand[i]];
    }
    return head;
}

// Функция вывода параметров списка на консоль
void printList(ListNode* list) {
    ListNode* current = list;
    while (current) {
        std::cout << "This: " << current << std::endl 
                  << "Next: " << current->next << std::endl
                  << "Prev: " << current->prev << std::endl
                  << "Rand: " << current->rand << std::endl
                  << "Data: " << current->data << std::endl
                  << std::endl;
        current = current->next;
    }
}

int main()
{
    #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    #endif
    
    ListNode* head_list;
    head_list = createList("inlet.in");
    printList(head_list);
    
    serialize(head_list, "outlet.out");

    ListNode* read_list;
    read_list = deserialize("outlet.out");
    printList(read_list);

    std::cout << "Enter to exit..." << std::endl;
    std::cin.get();
}

