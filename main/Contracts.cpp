#if BH_CONTRACT_HANDLER_ENABLED

#include <contracts>
#include <cstdio>
#include <meta>
#include <type_traits>

void handle_contract_violation(
    const std::contracts::contract_violation &violation) noexcept {
  std::fprintf(stderr, "Contract Violated: %s\n", violation.comment());
  auto location = violation.location();

  template for (constexpr auto info :
                std::define_static_array(std::meta::members_of(
                    ^^decltype(location),
                    std::meta::access_context::current()))) {
    if constexpr (std::meta::is_function(info) && std::meta::is_const(info) &&
                  std::meta::parameters_of(info).empty()) {
      constexpr auto name = std::meta::identifier_of(info);
      const auto value = location.[:info:]();
      if constexpr (std::is_integral_v<decltype(value)>) {
        std::fprintf(stderr, "%.*s: %lu\n", static_cast<int>(name.size()),
                     name.data(), static_cast<unsigned long>(value));
      } else {
        std::fprintf(stderr, "%.*s: %s\n", static_cast<int>(name.size()),
                     name.data(), value);
      }
    }
  }
  std::fflush(stderr);
}

#endif
