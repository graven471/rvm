#include "rivendell.hpp"
#include "elf/reader.hpp"
#include "error.hpp"
#include <cstring>
#include <experimental/scope>
#include <print>
#include <sys/mman.h>
#include <unistd.h>

namespace rvm {

using std::experimental::scope_exit;

Result<Image> Image::load(const std::string& file_name) noexcept {
    i32 fd = open(file_name.c_str(), O_RDONLY);

    if (fd == -1) [[unlikely]]
        return fail(ErrorCode::FileOpenFailed);

    auto close_guard = scope_exit([fd] -> void { close(fd); });

    struct stat st{};

    if (fstat(fd, &st) != 0) [[unlikely]]
        return fail(ErrorCode::InternalError, "stat() error");

    usize file_len = static_cast<usize>(st.st_size);
    void* ptr      = mmap(nullptr, file_len, PROT_READ, MAP_PRIVATE, fd, 0);

    if (ptr == MAP_FAILED) [[unlikely]]
        /* "mmap failed" is < 15 bytes so no heap allocation less chance to throw :) */
        return fail(ErrorCode::AllocationFailed, "mmap failed");

    auto mmap_guard = scope_exit([ptr, file_len] -> void { munmap(ptr, file_len); });

    std::span<const u8> view{reinterpret_cast<const u8*>(ptr), file_len};

    if (view.size() < ELF64_HDR_SIZE)
        return fail(ErrorCode::InvalidElf, "file is too small");

    Reader reader{view};

    // test
    auto file_header = reader.read_raw_unchecked<Elf64_Ehdr>();
    std::println("{}", file_header.e_machine);

    mmap_guard.release();
    return Image(file_len, ptr, view, Reader{view});
}

}; // namespace rvm
