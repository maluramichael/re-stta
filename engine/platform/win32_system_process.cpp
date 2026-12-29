#include "platform/process.h"

#include <windows.h>

#include <algorithm>

namespace restta::platform {

namespace {

std::wstring widen(const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

}  // namespace

struct ChildPipe::Impl {
    HANDLE process = nullptr;
    HANDLE input = nullptr;
};

ChildPipe::ChildPipe() : impl_(std::make_unique<Impl>()) {}

ChildPipe::~ChildPipe() {
    finish();
}

bool ChildPipe::start(const std::vector<std::string>& args, const std::string& log_path) {
    finish();
    std::wstring line;
    for (const std::string& a : args) {
        if (!line.empty()) line += L' ';
        line += L'"' + widen(a) + L'"';
    }
    SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE read_end = nullptr, write_end = nullptr;
    if (!CreatePipe(&read_end, &write_end, &inherit, 1 << 22)) return false;
    SetHandleInformation(write_end, HANDLE_FLAG_INHERIT, 0);
    const HANDLE log = CreateFileW(widen(log_path).c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = read_end;
    si.hStdOutput = log;
    si.hStdError = log;
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE,
                                   CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &si, &pi);
    CloseHandle(read_end);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    if (!ok) {
        CloseHandle(write_end);
        return false;
    }
    CloseHandle(pi.hThread);
    impl_->process = pi.hProcess;
    impl_->input = write_end;
    return true;
}

bool ChildPipe::write(const uint8_t* data, size_t size) {
    if (!impl_->input) return false;
    while (size > 0) {
        const DWORD want = static_cast<DWORD>(std::min<size_t>(size, 1u << 20));
        DWORD done = 0;
        if (!WriteFile(impl_->input, data, want, &done, nullptr) || done == 0) return false;
        data += done;
        size -= done;
    }
    return true;
}

int ChildPipe::finish(int limit_ms) {
    if (!impl_->process) return -1;
    CloseHandle(impl_->input);
    const DWORD limit = limit_ms < 0 ? INFINITE : static_cast<DWORD>(limit_ms);
    const bool late = WaitForSingleObject(impl_->process, limit) == WAIT_TIMEOUT;
    if (late) {
        TerminateProcess(impl_->process, 1);
        WaitForSingleObject(impl_->process, INFINITE);  // ending takes a moment, then the log file is free
    }
    DWORD code = 1;
    GetExitCodeProcess(impl_->process, &code);
    CloseHandle(impl_->process);
    impl_->process = nullptr;
    impl_->input = nullptr;
    return late ? kTimedOut : static_cast<int>(code);
}

}  // namespace restta::platform
