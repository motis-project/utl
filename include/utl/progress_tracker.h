#pragma once

#include <chrono>
#include <cstdint>
#include <atomic>
#include <filesystem>
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace utl {

struct progress_tracker {
  using clock = std::chrono::steady_clock;

  static constexpr auto const kFinished = "FINISHED";

  struct step_timing {
    std::string status_;
    clock::duration duration_;
    unsigned count_;
  };

  struct summary {
    clock::time_point started_;
    clock::duration total_;
    std::vector<step_timing> steps_;
    bool finished_;
  };

  struct tracker_update {
    explicit tracker_update(progress_tracker* tracker)
        : tracker_{tracker}, lock_{tracker_->mutex_} {}
    ~tracker_update();

    tracker_update(tracker_update const&) = delete;
    tracker_update& operator=(tracker_update const&) = delete;
    tracker_update(tracker_update&&) = default;
    tracker_update& operator=(tracker_update&&) = default;

    tracker_update status(std::string const&);
    tracker_update context(std::string const&);
    tracker_update show_progress(bool);

    tracker_update reset_bounds();
    tracker_update out_bounds(float out_low, float out_high);
    tracker_update out_mod(float out_mod);
    tracker_update in_high(size_t in_high);

    progress_tracker* tracker_;
    std::unique_lock<std::mutex> lock_;
    bool status_changed_{false};
    bool bounds_changed_{false};
  };

  explicit progress_tracker(
      std::function<void(progress_tracker const&)> callback)
      : callback_{std::move(callback)} {}

  tracker_update status(std::string const&);
  tracker_update context(std::string const&);
  tracker_update show_progress(bool);

  tracker_update reset_bounds();
  tracker_update out_bounds(float out_low, float out_high);
  tracker_update out_mod(float out_mod);
  tracker_update in_high(size_t in_high);

  auto update_fn() {
    return [this](size_t new_in) { update_monotonic(new_in); };
  }
  auto increment_fn() {
    return [this]() { increment(); };
  }
  void update(size_t new_in);
  void increment(size_t inc = 1);
  void update_monotonic(size_t new_in);

  void update_out();

  summary get_summary() const;
  void restart_timing();

  void reset_timing();
  void record_step(clock::time_point now);

  std::function<void(progress_tracker const&)> callback_;

  mutable std::mutex mutex_;
  std::string status_;
  std::string context_;
  bool show_progress_{true};
  float out_low_{0.F};
  float out_high_{100.F};
  float out_mod_{1.F};
  size_t in_high_{100ULL};

  clock::time_point started_{clock::now()};
  clock::time_point step_start_{clock::now()};
  std::vector<step_timing> timings_;

  std::atomic_size_t in_{0ULL};
  std::atomic<float> out_{0.F};
  std::atomic<double> in_next_step_{0.0};
};

using progress_tracker_ptr = std::shared_ptr<progress_tracker>;

enum class progress_mode : std::uint8_t { kAuto, kBars, kPlain, kSilent };

struct global_progress_trackers {
  global_progress_trackers() = default;
  global_progress_trackers(global_progress_trackers const&) = delete;
  global_progress_trackers& operator=(global_progress_trackers const&) = delete;
  global_progress_trackers(global_progress_trackers&&) = delete;
  global_progress_trackers& operator=(global_progress_trackers&&) = delete;

  progress_tracker_ptr get_tracker(std::string const& name);

  bool has_trackers();
  void print();
  void print_summary(std::ostream&,
                     std::chrono::system_clock::time_point started,
                     std::chrono::steady_clock::duration total_wall);
  void clear();

  std::mutex mutex_;
  progress_mode mode_{progress_mode::kSilent};
  unsigned last_print_height_{0U};
  std::map<std::string, progress_tracker_ptr> trackers_;
  std::map<std::string, std::string> plain_lines_;
  progress_tracker_ptr active_tracker_;
};

global_progress_trackers& get_global_progress_trackers();

progress_tracker_ptr activate_progress_tracker(progress_tracker_ptr);
progress_tracker_ptr activate_progress_tracker(std::string const&);
progress_tracker_ptr get_active_progress_tracker();
progress_tracker_ptr get_active_progress_tracker_or_activate(
    std::string const&);

// if summary_path is given, a timing summary is appended to that file on
// destruction, so that repeated runs accumulate in the same file
struct global_progress_bars {
  explicit global_progress_bars(
      progress_mode = progress_mode::kAuto,
      std::optional<std::filesystem::path> summary_path = std::nullopt);
  explicit global_progress_bars(
      bool const silent,
      std::optional<std::filesystem::path> summary_path = std::nullopt)
      : global_progress_bars{
            silent ? progress_mode::kSilent : progress_mode::kAuto,
            std::move(summary_path)} {}
  ~global_progress_bars();

  global_progress_bars(global_progress_bars const&) = delete;
  global_progress_bars(global_progress_bars&&) = delete;
  global_progress_bars& operator=(global_progress_bars const&) = delete;
  global_progress_bars& operator=(global_progress_bars&&) = delete;

  progress_mode old_mode_;
  std::optional<std::filesystem::path> summary_path_;
  std::chrono::system_clock::time_point start_time_{
      std::chrono::system_clock::now()};
  std::chrono::steady_clock::time_point start_{
      std::chrono::steady_clock::now()};
};

}  // namespace utl
