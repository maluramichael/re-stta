#include "platform/process.h"

#include <cstdio>
#include <sys/wait.h>

namespace restta::platform {

struct ChildPipe::Impl {
    std::FILE* pipe = nullptr;
};

ChildPipe::ChildPipe() : impl_(std::make_unique<Impl>()) {}

ChildPipe::~ChildPipe() {
    finish();
}

bool ChildPipe::start(const std::vector<std::string>& args, const std::string& log_path) {
    finish();
    const auto quoted = [](const std::string& a) {
        std::string q = "'";
        for (const char c : a) q += c == '\'' ? std::string("'\\''") : std::string(1, c);
        return q + "'";
    };
    std::string line;
    for (const std::string& a : args) line += quoted(a) + " ";
    line += "> " + quoted(log_path) + " 2>&1";
    impl_->pipe = popen(line.c_str(), "w");
    return impl_->pipe != nullptr;
}

bool ChildPipe::write(const uint8_t* data, size_t size) {
    return impl_->pipe && std::fwrite(data, 1, size, impl_->pipe) == size;
}

int ChildPipe::finish() {
    if (!impl_->pipe) return -1;
    const int status = pclose(impl_->pipe);
    impl_->pipe = nullptr;
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

}  // namespace restta::platform
