#pragma once

#include <seq/step.hpp>

#include <stdx/ct_string.hpp>
#include <stdx/cx_vector.hpp>
#include <stdx/panic.hpp>
#include <stdx/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace seq {
enum struct direction : std::uint8_t { FORWARD, BACKWARD };

template <stdx::ct_string, typename LogPolicy, std::size_t NumSteps>
struct impl {
    stdx::cx_vector<func_ptr, NumSteps> _forward_steps{};
    stdx::cx_vector<func_ptr, NumSteps> _backward_steps{};
    std::size_t next_step{};

    status prev_status{status::DONE};
    direction prev_direction{direction::BACKWARD};

    using node_t = rt_step;

    template <typename /*Nexus*/, typename CTNode>
    constexpr static auto create_node(CTNode n) -> node_t {
        return n;
    }

    constexpr explicit(true) impl(stdx::span<node_t const, NumSteps> steps) {
        for (auto const &step : steps) {
            _forward_steps.push_back(step.forward_ptr);
            _backward_steps.push_back(step.backward_ptr);
        }
    }

  private:
    // step_forward/step_backward index into _forward_steps/_backward_steps
    // using next_step. Their precondition (next_step in range) is currently
    // guaranteed only by go(): can_continue<dir>() gates the main loop and the
    // resume condition gates the in-flight step. That coupling is implicit and
    // non-local, so a future change to go() or a new caller could index out of
    // bounds and call through a garbage function pointer. Check the
    // precondition here so a violation fails fast via the configured panic
    // handler (and is ill-formed during constant evaluation) instead of being
    // silent undefined behavior.
    constexpr auto step_forward() -> status {
        using namespace stdx::literals;
        if (next_step >= _forward_steps.size()) {
            stdx::panic<"seq::impl::step_forward called with next_step out of "
                        "range (sequence already at the end)"_cts>();
        }
        if (_forward_steps[next_step]() == status::NOT_DONE) {
            return status::NOT_DONE;
        }
        ++next_step;
        return status::DONE;
    }

    constexpr auto step_backward() -> status {
        using namespace stdx::literals;
        // next_step is unsigned: when it is 0, next_step - 1 wraps to SIZE_MAX
        // and the index below is wildly out of bounds.
        if (next_step == 0) {
            stdx::panic<"seq::impl::step_backward called with next_step == 0 "
                        "(sequence already at the start)"_cts>();
        }
        if (_backward_steps[next_step - 1]() == status::NOT_DONE) {
            return status::NOT_DONE;
        }
        --next_step;
        return status::DONE;
    }

    template <direction dir> constexpr auto step() -> status {
        if constexpr (dir == direction::FORWARD) {
            return step_forward();
        } else {
            return step_backward();
        }
    }

    template <direction dir>
    [[nodiscard]] constexpr auto can_continue() const -> bool {
        if constexpr (dir == direction::FORWARD) {
            return next_step < NumSteps;
        } else {
            return next_step > 0;
        }
    }

    template <direction dir>
    [[nodiscard]] constexpr static auto opposite() -> direction {
        if constexpr (dir == direction::FORWARD) {
            return direction::BACKWARD;
        } else {
            return direction::FORWARD;
        }
    }

    template <direction dir> constexpr auto go() -> status {
        constexpr direction opposite_dir = opposite<dir>();

        // check if previous direction has finished or not
        if (prev_direction == opposite_dir && prev_status == status::NOT_DONE &&
            step<opposite_dir>() == status::NOT_DONE) {
            return status::NOT_DONE;
        }

        prev_direction = dir;

        // proceed in the requested direction
        while (can_continue<dir>()) {
            if (step<dir>() == status::NOT_DONE) {
                prev_status = status::NOT_DONE;
                return status::NOT_DONE;
            }
        }

        prev_status = status::DONE;
        return status::DONE;
    }

  public:
    constexpr auto forward() -> status { return go<direction::FORWARD>(); }
    constexpr auto backward() -> status { return go<direction::BACKWARD>(); }
};
} // namespace seq
