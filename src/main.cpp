import std;
import program.impl;

namespace program
{
     struct ArgumentView
     {
          struct sentinel
          {
          };

          struct iterator
          {
               using value_type = std::string_view;
               using difference_type = std::ptrdiff_t;
               using iterator_concept = std::forward_iterator_tag;

               iterator() = default;
               explicit iterator(std::string_view bytes) : remaining(bytes), separator(bytes.find('\0'))
               {
               }

               value_type operator*() const
               {
                    return remaining.substr(0, separator);
               }
               iterator& operator++()
               {
                    remaining.remove_prefix(separator == std::string_view::npos ? remaining.size() : separator + 1);
                    separator = remaining.find('\0');
                    return *this;
               }
               iterator operator++(int)
               {
                    auto previous = *this;
                    ++*this;
                    return previous;
               }
               friend bool operator==(iterator left, iterator right)
               {
                    return left.remaining.data() == right.remaining.data() &&
                           left.remaining.size() == right.remaining.size();
               }
               friend bool operator==(iterator current, sentinel)
               {
                    return current.remaining.empty();
               }

          private:
               std::string_view remaining;
               std::size_t separator = std::string_view::npos;
          };

          iterator begin() const
          {
               auto first = iterator(impl::ArgumentBytes());
               if (first != sentinel{}) ++first;
               return first;
          }
          sentinel end() const
          {
               return {};
          }
     };

     class ProgramName
     {
     public:
          struct sentinel
          {
               const char* last{};

               friend bool operator==(const char* current, sentinel end)
               {
                    return current == end.last;
               }
               friend std::ptrdiff_t operator-(sentinel end, const char* current)
               {
                    return end.last - current;
               }
               friend std::ptrdiff_t operator-(const char* current, sentinel end)
               {
                    return current - end.last;
               }
          };

          ProgramName() : ProgramName(impl::ReadName())
          {
          }

          const char* data() const
          {
               return bytes.get();
          }
          std::size_t size() const
          {
               return length;
          }
          const char* begin() const
          {
               return data();
          }
          sentinel end() const
          {
               return {data() + size()};
          }
          operator std::filesystem::path() const
          {
               return impl::NamePath(std::string_view(*this));
          }

     private:
          explicit ProgramName(std::string_view value)
              : bytes(std::make_unique_for_overwrite<char[]>(value.size() + 1)), length(value.size())
          {
               std::ranges::copy(value, bytes.get());
          }

          std::unique_ptr<char[]> bytes;
          std::size_t length;
     };

     inline constexpr ArgumentView arguments;
     inline const ProgramName name;
} // namespace program

template <> struct std::formatter<program::ProgramName> : std::formatter<std::string_view>
{
     auto format(const program::ProgramName& value, std::format_context& context) const
     {
          return std::formatter<std::string_view>::format(std::string_view(value), context);
     }
};

static_assert(std::ranges::forward_range<program::ArgumentView>);
static_assert(std::sentinel_for<program::ArgumentView::sentinel, program::ArgumentView::iterator>);
static_assert(std::ranges::contiguous_range<const program::ProgramName>);
static_assert(std::sized_sentinel_for<program::ProgramName::sentinel, const char*>);
static_assert(std::convertible_to<const program::ProgramName&, std::filesystem::path>);

int main()
{
     std::println("Program: '{}'", program::name);
     for (auto argument : program::arguments) std::print("'{}' ", argument);
     std::println();

     std::string_view name(program::name);
     std::filesystem::path path = program::name;
     std::println("{} called with {}. Size = {}", name, program::arguments, file_size(path));
}
