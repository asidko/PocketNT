// Searches in one folder by NtQueryDirectoryFile: for one name, by the signs that FindFirstFile makes of the DOS forms, and what later
// calls with the same handle get.
#include <windows.h>
#include <winternl.h>

#include <cstdio>
#include <initializer_list>

extern "C" NTSTATUS NTAPI NtQueryDirectoryFile(HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID, PIO_STATUS_BLOCK, PVOID, ULONG,
                                               FILE_INFORMATION_CLASS, BOOLEAN, PUNICODE_STRING, BOOLEAN);

static const wchar_t kDir[] = L"C:\\t\\searches\\";
static const wchar_t *const kFiles[] = {L"Report.txt", L"report.txt.bak", L"Report", L"A long name.txt",
                                        L"\u017C\u00F3\u0142\u0107.txt", L"b.c"};

static HANDLE open() {
    return CreateFileW(kDir, FILE_LIST_DIRECTORY | SYNCHRONIZE, 7, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
}
static void make(const wchar_t *name) {
    wchar_t path[MAX_PATH];
    CloseHandle(CreateFileW(lstrcatW(lstrcpyW(path, kDir), name), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr));
}
static void remove(const wchar_t *name) {
    wchar_t path[MAX_PATH];
    DeleteFileW(lstrcatW(lstrcpyW(path, kDir), name));
}
static void show(const wchar_t *s, int n) {
    for (int i = 0; i < n; ++i) s[i] < 128 ? printf("%c", s[i]) : printf("<%x>", s[i]);
}
// One call: prints the names it gets, or else its status.
static bool ask(HANDLE h, const wchar_t *mask, bool again = false, bool single = false) {
    alignas(8) static char b[4096];
    UNICODE_STRING m;
    IO_STATUS_BLOCK io;
    RtlInitUnicodeString(&m, mask);
    const NTSTATUS s = NtQueryDirectoryFile(h, nullptr, nullptr, nullptr, &io, b, sizeof b, static_cast<FILE_INFORMATION_CLASS>(12), single,
                                            mask ? &m : nullptr, again);  // FileNamesInformation
    if (s) return printf(" %lX", s), false;
    for (ULONG at = 0;;) {
        const ULONG next = *reinterpret_cast<ULONG *>(b + at);
        printf(" [");
        show(reinterpret_cast<wchar_t *>(b + at + 12), *reinterpret_cast<ULONG *>(b + at + 8) / 2);
        printf("]");
        if (!next) return true;
        at += next;
    }
}
static void all(const wchar_t *mask) {
    HANDLE h = open();
    show(mask, lstrlenW(mask));
    printf(":");
    while (ask(h, mask)) {}
    ask(h, mask);  // once more, behind the end
    printf("\n");
    CloseHandle(h);
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    CreateDirectoryW(kDir, nullptr);
    remove(L"new.txt");
    for (auto name : kFiles) make(name);
    CreateDirectoryW(L"C:\\t\\searches\\Folder", nullptr);

    // This volume has no short names.
    for (auto name : {L"Report.txt", L"REPORT.TXT", L"report", L"report.tx", L"eport.txt", L"FOLDER", L"\u017B\u00D3\u0141\u0106.TXT",
                      L"ALONGN~1.TXT", L"none"})
        all(name);
    for (auto mask : {L"*", L"rep*", L"*.TXT", L"b?c", L"<.txt", L"report\"txt", L"report\"", L"report.txt\"*", L"b>>>.c", L"none*"})
        all(mask);

    HANDLE h = open();
    printf("one name:");
    ask(h, L"report.txt");
    ask(h, L"report.txt");
    printf(", from the start:");
    ask(h, L"report.txt", true);
    ask(h, L"report.txt");
    CloseHandle(h);
    h = open();
    printf("\none at a time, other masks later:");
    ask(h, L"report*", false, true);
    ask(h, L"b.c", false, true);  // only the mask of the first call counts
    ask(h, nullptr, false, true);
    ask(h, L"b.c", false, true);
    printf(", from the start:");
    ask(h, L"report*", true, true);
    ask(h, L"b.c", false, true);
    CloseHandle(h);
    h = open();
    printf("\nnot there:");
    ask(h, L"NEW.TXT");
    ask(h, L"NEW.TXT", true);
    make(L"new.txt");
    printf(", made:");
    ask(h, L"NEW.TXT", true);
    remove(L"new.txt");
    printf(", deleted:");
    ask(h, L"NEW.TXT", true);
    CloseHandle(h);
    printf("\n");

    for (auto name : kFiles) remove(name);
    RemoveDirectoryW(L"C:\\t\\searches\\Folder");
    printf("empty again: %d\n", RemoveDirectoryW(kDir) != 0);
}
