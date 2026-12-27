#pragma once

#include "common.hpp"
#include <bit>
#include <boost/pfr/core.hpp>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <format>
#include <optional>
#include <span>
#include <type_traits>

namespace rvm {

template<typename T>
concept ReadableInteger =
  std::is_integral_v<T> && !std::same_as<std::remove_cv_t<T>, bool> && std::same_as<T, std::remove_cv_t<T>>;

template<std::endian E>
concept ValidEndian = E == std::endian::little || E == std::endian::big;

template<typename T>
concept RawReadable =
  std::is_trivially_copyable_v<T> && std::default_initializable<T> && std::same_as<T, std::remove_cv_t<T>>
  && !std::is_pointer_v<T> && !std::is_array_v<T> && !std::same_as<T, bool>;

class Reader
{
public:
  // constructors
  explicit Reader(std::span<const std::byte> data) noexcept : _data{ data } {};
  explicit Reader(std::span<const u8> data) noexcept : Reader{ std::as_bytes(data) } {}
  Reader(const u8 *ptr, usize len) noexcept : Reader{ std::as_bytes(std::span{ ptr, len }) } {};
  Reader(const std::byte *ptr, usize len) noexcept : Reader{ std::span{ ptr, len } } {};

  [[nodiscard]] constexpr usize pos() const noexcept { return _pos; }
  [[nodiscard]] constexpr const std::byte *data() const noexcept { return _data.data(); }

  constexpr void skip(usize bytes) noexcept
  {
    assert(bytes <= _data.size() - _pos);
    _pos += bytes;
  }

  constexpr void seek(usize offset) noexcept
  {
    assert(offset <= _data.size());
    _pos = offset;
  }

  template<ReadableInteger T, std::endian E = std::endian::little>
    requires ValidEndian<E>
  [[nodiscard]] constexpr T read_unchecked() noexcept
  {
    T value;
    std::memcpy(&value, _data.subspan(_pos, sizeof(T)).data(), sizeof(T));
    _pos += sizeof(T);

    if constexpr (E != std::endian::native) { value = std::byteswap(value); }

    return value;
  }

  template<typename T> [[nodiscard]] constexpr T deserialize(std::endian order) noexcept
  { return read_value<T>(order); }

  template<ReadableInteger T, std::endian E = std::endian::little>
    requires ValidEndian<E>
  [[nodiscard("this may return nullopt use unchecked version if you wanna discard error")]]
  constexpr auto read_checked() noexcept -> std::optional<T>
  {
    if (sizeof(T) > _data.size() - _pos) [[unlikely]] { return std::nullopt; }

    return read_unchecked<T, E>();
  }

  template<ReadableInteger T> [[nodiscard]] constexpr std::optional<T> read_checked(std::endian order) noexcept
  {
    const auto value = read_checked<T, std::endian::native>();
    if (!value) { return std::nullopt; }
    return order == std::endian::native ? value : std::byteswap(*value);
  }

  template<ReadableInteger T> [[nodiscard]] constexpr T read_unchecked(std::endian order) noexcept
  {
    const auto value = read_unchecked<T, std::endian::native>();
    return order == std::endian::native ? value : std::byteswap(value);
  }

  // (todo): fix this when clang supports static reflection walk through T check padding and all
  // and give compile time error LLVM please add reflection :(

  template<RawReadable T> [[nodiscard]] constexpr T read_raw_unchecked() noexcept
  {
    const usize len = sizeof(T);
    T value;

    std::memcpy(&value, _data.subspan(_pos, len).data(), len);
    _pos += len;
    return value;
  }

  template<RawReadable T> [[nodiscard]] constexpr std::optional<T> read_raw_checked() noexcept
  {
    const usize len = sizeof(T);

    if (_pos + len > _data.size()) [[unlikely]] { return std::nullopt; }

    return read_raw_unchecked<T>();
  }

private:
  template<typename T> struct is_std_array : std::false_type
  {
  };

  template<typename T, std::size_t N> struct is_std_array<std::array<T, N>> : std::true_type
  {
  };

  template<typename T> static constexpr bool is_std_array_v = is_std_array<T>::value;

  template<typename T> [[nodiscard]] constexpr T read_value(std::endian order) noexcept
  {
    if constexpr (std::integral<T> && !std::same_as<T, bool>) {
      return read_unchecked<T>(order);

    } else if constexpr (std::is_enum_v<T>) {
      using U = std::underlying_type_t<T>;
      return static_cast<T>(read_value<U>(order));

    } else if constexpr (is_std_array_v<T>) {
      T arr{};

      for (auto &element : arr) { element = read_value<typename T::value_type>(order); }

      return arr;

    } else if constexpr (std::is_aggregate_v<T> && std::is_class_v<T>) {
      T obj{};

      boost::pfr::for_each_field(obj, [&](auto &field) {
        using M = std::remove_cvref_t<decltype(field)>;
        field = read_value<M>(order);
      });

      return obj;

    } else {
      static_assert(false, "Unsupported deserialization type");
    }
  }

  std::span<const std::byte> _data;
  usize _pos{};
};

static_assert(std::is_nothrow_move_constructible_v<Reader>);

}// namespace rvm

template<> struct std::formatter<rvm::Reader>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const rvm::Reader &reader, std::format_context &ctx) const
  {
    return std::format_to(
      ctx.out(), "Reader{{ pos: {}, ptr: {} }}", reader.pos(), static_cast<const void *>(reader.data()));
  }
};
