#include <stdio.h>
#include <Windows.h>

size_t G_MAX_CHAR_SIZE = 500; // Default value
size_t G_MAX_TOTAL_SIZE = 520; // Default value

// Struct
typedef struct
{
    int len;
    char owner[20];
    char msg[];
} PACKET;

// Gracefully get rid of unnessary memory
void handleItemsSafely(HANDLE* listener, LPVOID* write_or_read, const char* errMsg, const bool isErr) {
    if (errMsg != NULL && isErr) {
        DWORD lastErr = GetLastError();
        fprintf(stderr, errMsg);
    }
    if (listener != NULL) {
        CloseHandle(*listener);
    }
    if (write_or_read != NULL) {
        UnmapViewOfFile(write_or_read);
    }
}

// Setup shared memory space && Max memory size
HANDLE initializeListenerObject(const char* NAME, size_t* MAX_CHAR_SIZE)
{
    LPCWSTR convertedName = (LPCWSTR)NAME;
    DWORD convertedSize = sizeof(PACKET) + (int)MAX_CHAR_SIZE;
    HANDLE map = CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, convertedSize, convertedName);

    G_MAX_CHAR_SIZE = (size_t)convertedSize + sizeof(PACKET);
    G_MAX_TOTAL_SIZE = (size_t)convertedSize;

    if (map == NULL)
    {
        fprintf(stderr, "CConn_err: Failed to create shared memory process");
        return NULL;
    }
    else
    {
        printf("\nsucess");
        return map;
    }
}

void writeMsg(const char* receptient, const char* owner, const char* msg) {
    // Open up shared memory && Error checking
    HANDLE listener = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, (LPCSTR)receptient);
    if (!listener) {
        handleItemsSafely(&listener, NULL, "CConn_err: Failed to open file map of shared memory.", true);
        return;
    }

    // Attempt to view shared memory
    LPVOID write = MapViewOfFile(listener, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!write) {
        handleItemsSafely(&listener, NULL, "CConn_err: Failed to map view of shared memory.", true);
        return;
    }

    // NULL checker
    if (msg == NULL || owner == NULL) {
        handleItemsSafely(&listener, &write, "CConn_non_crt_err: Msg is NULL, not sending message.", true);
        return;
    }

    // More error checking (include buffer overflow)
    size_t MSG_LEN = strlen(msg) + 1;
    size_t OWNER_LEN = strlen(owner) + 1;
    if (MSG_LEN > G_MAX_CHAR_SIZE || OWNER_LEN > 20) {
        handleItemsSafely(&listener, &write, "CConn_non_crt_err: Msg or owner is bigger than allocated char size, not sending message.", true);
        return;
    }

    // Allocating Memory for struct
    PACKET* packet = (PACKET*)malloc(sizeof(PACKET) + MSG_LEN);
    if (packet == NULL) {
        handleItemsSafely(&listener, &write, "CConn_err: Failed to allocate mem to struct.", true);
        return;
    }

    // Prepare message
    packet->len = MSG_LEN;
    strcpy_s(packet->msg, packet->len, msg);
    strcpy_s(packet->owner, packet->len, owner);

    // Send it and clean up
    memcpy_s(write, G_MAX_TOTAL_SIZE, packet, sizeof(PACKET) + MSG_LEN);
    free(packet);
    UnmapViewOfFile(write);
}


void setupListener(const char* NAME, HANDLE* listener) {
    // Attempt to open map view of file
    LPVOID read = MapViewOfFile(*listener, FILE_MAP_ALL_ACCESS, 0, 0, G_MAX_TOTAL_SIZE);
    if (!read) {
        handleItemsSafely(NULL, &read, "CConn_non_crt_err: Msg or owner is bigger than allocated char size, not sending message.", true);
        return;
    }

    // Owner len check
    size_t OWNER_LEN = strlen(NAME) + 1;
    if (OWNER_LEN > 20) {
        handleItemsSafely(NULL, &read, "CConn_non_crt_err: Msg or owner is bigger than allocated char size, not sending message.", true);
        return;
    }

    // Allocating mem, converting the shared_mem into custom struct (packet)
    PACKET* pack = (PACKET*)read; 
    HANDLE mutex;
    char* prevMsg = (char*)malloc(G_MAX_CHAR_SIZE);
    if (prevMsg == NULL) {
        handleItemsSafely(NULL, &read, "CConn_err: Failed to open file map of shared memory.", true);
        return;
    }
    prevMsg[0] = '\0';

    // Listen for any new msgs
    while (1) {
        Sleep(1);
        if (strcmp(prevMsg, pack->msg) != 0 && pack->len < G_MAX_CHAR_SIZE) {
            // create the mutex
            mutex = CreateMutexA(NULL, FALSE, NAME);
            if (mutex == NULL) {
                fprintf(stderr, "CConn_err: Failed to create mutex.");
                continue;
            }

            // Do work
            WaitForSingleObject(mutex, INFINITE);
            strcpy_s(prevMsg, pack->len, pack->msg);
            const char* currentMsg = prevMsg;

            // Print
            printf(currentMsg);

            // Release
            ReleaseMutex(mutex);
            CloseHandle(mutex);
        }
    }

    UnmapViewOfFile(read);
    free(prevMsg);
}

int main()
{


}
