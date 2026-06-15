#pragma once

#include <nexus/detail/nexus_details.hpp>
#include <nexus/service.hpp>

#include <stdx/ct_string.hpp>

#include <boost/mp11/algorithm.hpp>

#include <type_traits>

namespace cib {
/**
 * Combines all components in a single location so their features can
 * extend services.
 *
 * @tparam Config
 *      Project configuration class that contains a single constexpr static
 *      "config" field describing the cib::config
 *
 * @see cib::config
 */

template <typename Config> struct nexus {
    template <typename T>
    constexpr static auto service_v =
        initialized<Config, T>::value
            .template build<initialized<Config, T>, nexus>();

    template <typename T> constexpr static auto service() {
        return service_v<T>();
    }

    template <stdx::ct_string Name> constexpr static auto service() {
        using Exports = decltype(Config::config.get_exports());
        using Idx =
            boost::mp11::mp_find_if_q<Exports, detail::matching_name<Name>>;
        if constexpr (Idx::value == boost::mp11::mp_size<Exports>::value) {
            STATIC_ASSERT(
                false, "Trying to invoke a service ({}) that is not exported",
                Name);
        } else {
            return service<boost::mp11::mp_at<Exports, Idx>>();
        }
    }

    static auto init() -> void {
        // Wire every service's interface pointer first, before any by-name
        // thunk is registered. Splitting init() into two ordered passes makes
        // it independent of the order in which initialized_builders enumerates
        // services: that order is fixed per-Config but can differ between
        // compilers (GCC vs Clang) for services that have no ordering edge
        // between them. With a single interleaved pass, a cross-service
        // reference made while wiring is in progress can observe a peer whose
        // interface/by-name slot has not been assigned yet, which panics on
        // one compiler but not the other.
        auto const init_interface = []<builder_meta T> {
            cib::service<T> =
                to_interface<typename T::interface_t>(service_v<T>);
        };
        auto const init_by_name = []<builder_meta T> {
            if constexpr (requires { T::name; }) {
                using R = decltype(service<T>());
                cib::invoke_service<T::name, R> = []() -> R {
                    return service<T::name>();
                };
            }
        };
        initialized_builders<Config>.apply([&]<typename... Ts>(Ts const &...) {
            (init_interface.template
             operator()<std::remove_cvref_t<typename Ts::Service>>(),
             ...);
            (init_by_name.template
             operator()<std::remove_cvref_t<typename Ts::Service>>(),
             ...);
        });
    }
};
} // namespace cib
