module;

#ifdef _WIN32
#include <shellapi.h>
#include <windows.h>
#else
#include <cstdio>
#endif

export module program.impl;
import std;

namespace program
{
     namespace impl
     {
#ifdef _WIN32
          std::string Utf8(std::wstring_view value)
          {
               if (value.empty()) return {};
               const auto length = static_cast<int>(value.size());
               const auto size = ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), length, nullptr, 0,
                                                       nullptr, nullptr);
               if (size == 0) throw std::runtime_error("cannot encode command line as UTF-8");

               std::string result(static_cast<std::size_t>(size), '\0');
               if (::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), length, result.data(), size,
                                         nullptr, nullptr) == 0)
                    throw std::runtime_error("cannot encode command line as UTF-8");
               return result;
          }

          std::string ReadArguments()
          {
               int count = 0;
               const auto release = [](wchar_t** block)
               {
                    ::LocalFree(block);
               };
               const std::unique_ptr<wchar_t*[], decltype(release)> entries(
                    ::CommandLineToArgvW(::GetCommandLineW(), & count), release);
               if (!entries) throw std::runtime_error("cannot decode Windows command line");

               std::string result;
               for (auto i : std::views::indices(count))
               {
                    result += Utf8(entries[static_cast<std::size_t>(i)]);
                    result.push_back('\0');
               }
               return result;
          }

          export std::string ReadName()
          {
               std::wstring path(256, L'\0');
               while (true)
               {
                    const auto size = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
                    if (size == 0) throw std::runtime_error("cannot read Windows module path");
                    if (size < path.size()) return Utf8(std::wstring_view(path.data(), size));
                    path.resize(path.size() * 2);
               }
          }
#else
          std::string ReadArguments()
          {
               const std::unique_ptr<std::FILE, decltype(&std::fclose)> file(std::fopen("/proc/self/cmdline", "rb"),
                                                                             &std::fclose);
               if (!file) throw std::runtime_error("cannot open /proc/self/cmdline");

               std::string result;
               std::array<char, 4096> buffer;
               while (const auto size = std::fread(buffer.data(), 1, buffer.size(), file.get()))
                    result.append(buffer.data(), size);
               if (std::ferror(file.get())) throw std::runtime_error("cannot read /proc/self/cmdline");
               return result;
          }
#endif
          export std::string_view ArgumentBytes()
          {
               static const auto bytes = ReadArguments();
               return bytes;
          }

#ifndef _WIN32
          export std::string_view ReadName()
          {
               const auto bytes = ArgumentBytes();
               return bytes.substr(0, bytes.find('\0'));
          }
#endif
          export std::filesystem::path NamePath(std::string_view value)
          {
#ifdef _WIN32
               return std::filesystem::path(std::u8string(value.begin(), value.end()));
#else
               return std::filesystem::path(value);
#endif
          }
     } // namespace impl

} // namespace program
