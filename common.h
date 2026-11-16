#pragma once
#include <fstream>
#include <string>
#include <cstring>

#define MUTEX_NAME "Lab4_FileMutex"
#define EMPTY_NAME "Lab4_EmptySlots"
#define FULL_NAME  "Lab4_FullSlots"
#define READY_NAME "Lab4_SenderReady"

const int MSG_LEN = 20;

struct Header {
    int head;
    int tail;
    int capacity;
};

inline long long recordOffset(int index) {
    return (long long)sizeof(Header) + (long long)index * MSG_LEN;
}

inline Header readHeader(std::fstream& f) {
    Header h{};
    f.seekg(0, std::ios::beg);
    f.read(reinterpret_cast<char*>(&h), sizeof(h));
    return h;
}

inline void writeHeader(std::fstream& f, const Header& h) {
    f.seekp(0, std::ios::beg);
    f.write(reinterpret_cast<const char*>(&h), sizeof(h));
    f.flush();
}