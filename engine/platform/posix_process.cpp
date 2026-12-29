#include "platform/process.h"

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <csignal>
#include <thread>

// The environment of this process. POSIX has no header that declares it everywhere.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
extern char** environ;

namespace restta::platform {

namespace {

// waitpid again after an interruption by a signal.
pid_t wait_for(pid_t pid, int& status, int options) {
    pid_t ended = 0;
    do ended = waitpid(pid, &status, options);
    while (ended < 0 && errno == EINTR);
    return ended;
}

}  // namespace

struct ChildPipe::Impl {
    pid_t pid = -1;
    int input = -1;
};

ChildPipe::ChildPipe() : impl_(std::make_unique<Impl>()) {}

ChildPipe::~ChildPipe() {
    finish();
}

// posix_spawn, not popen: a time limit needs the process id of the child.
bool ChildPipe::start(const std::vector<std::string>& args, const std::string& log_path) {
    finish();
    if (args.empty()) return false;
    int ends[2];
    if (pipe(ends) != 0) return false;
    // Not for other children: one that holds the write end keeps this child from seeing the end of its input.
    fcntl(ends[0], F_SETFD, FD_CLOEXEC);
    fcntl(ends[1], F_SETFD, FD_CLOEXEC);
    posix_spawn_file_actions_t files{};
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_adddup2(&files, ends[0], STDIN_FILENO);
    posix_spawn_file_actions_addopen(&files, STDOUT_FILENO, log_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    posix_spawn_file_actions_adddup2(&files, STDOUT_FILENO, STDERR_FILENO);
    std::vector<std::string> owned = args;  // argv of posix_spawn is not const
    std::vector<char*> argv;
    argv.reserve(owned.size() + 1);
    for (std::string& a : owned) argv.push_back(a.data());
    argv.push_back(nullptr);
    pid_t pid = -1;
    const bool started = posix_spawnp(&pid, argv[0], &files, nullptr, argv.data(), environ) == 0;
    posix_spawn_file_actions_destroy(&files);
    close(ends[0]);
    if (!started) {
        close(ends[1]);
        return false;
    }
    impl_->pid = pid;
    impl_->input = ends[1];
    return true;
}

bool ChildPipe::write(const uint8_t* data, size_t size) {
    if (impl_->input < 0) return false;
    while (size > 0) {
        const ssize_t done = ::write(impl_->input, data, size);
        if (done < 0 && errno == EINTR) continue;
        if (done <= 0) return false;
        data += done;
        size -= static_cast<size_t>(done);
    }
    return true;
}

int ChildPipe::finish(int limit_ms) {
    if (impl_->pid < 0) return -1;
    close(impl_->input);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(limit_ms);
    int status = 0;
    pid_t ended = wait_for(impl_->pid, status, limit_ms < 0 ? 0 : WNOHANG);
    while (ended == 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        ended = wait_for(impl_->pid, status, WNOHANG);
    }
    const bool late = ended == 0;
    if (late) {
        kill(impl_->pid, SIGKILL);
        ended = wait_for(impl_->pid, status, 0);
    }
    impl_->pid = -1;
    impl_->input = -1;
    if (late) return kTimedOut;
    return ended > 0 && WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

}  // namespace restta::platform
