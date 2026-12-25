#include "rivendell.hpp"
#include "elf/reader.hpp"
#include "error.hpp"
#include <cstring>
#include <experimental/scope>
#include <sys/mman.h>
#include <unistd.h>

namespace rvm {

using std::experimental::scope_exit;

Result<Image> Image::load(const std::string& file_name) noexcept {
    i32 fd = open(file_name.c_str(), O_RDONLY);

    if (fd == -1) [[unlikely]] {
        std::string message = std::strerror(errno);
        return fail(ErrorCode::FileOpenFailed, message);
    }

    auto close_guard = scope_exit([fd] -> void { close(fd); });

    struct stat st{};

    if (fstat(fd, &st) != 0) [[unlikely]] {
        std::string message = std::strerror(errno);
        return fail(ErrorCode::InternalError, message);
    }

    usize file_len = static_cast<usize>(st.st_size);
    void* ptr      = mmap(nullptr, file_len, PROT_READ, MAP_PRIVATE, fd, 0);

    if (ptr == MAP_FAILED) [[unlikely]] {
        std::string message = std::strerror(errno);
        return fail(ErrorCode::AllocationFailed, message);
    }

    auto mmap_guard = scope_exit([ptr, file_len] -> void { munmap(ptr, file_len); });

    std::span<const u8> view{reinterpret_cast<const u8*>(ptr), file_len};
    close(fd);

    if (view.size() < ELF64_HDR_SIZE)
        return fail(ErrorCode::InvalidElf, "file is too small");

    mmap_guard.release();
    return Image(file_len, ptr, view, Reader{view});
}

}; // namespace rvm
