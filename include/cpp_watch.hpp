#ifndef CPP_WATCH_HPP
#define CPP_WATCH_HPP

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace cpp_watch {

enum mode {
  IMMEDIATE,
  BUFFERED,
  BOTH,
};

enum unit {
  NS,
  US,
  MS,
  S,
  AUTO,
};

enum path_style {
  FILENAME,
  FULL,
  SOURCE_PATH,
};

enum occurrence_mode {
  OCCURRENCE_OFF,
  OCCURRENCE_AUTO,
  OCCURRENCE_ALL,
  OCCURRENCE_SLOWEST,
};

#ifdef CPP_WATCH_DISABLE

inline void set_mode(mode) {}
inline void set_unit(unit) {}
inline void set_precision(int) {}
inline void set_color(bool) {}
inline void set_path_style(path_style) {}
inline void set_show_location(bool) {}
inline void set_show_split(bool) {}
inline void set_show_percent(bool) {}
inline void set_show_rest(bool) {}
inline void set_show_watch_events(bool) {}
inline void set_occurrence_mode(occurrence_mode) {}
inline void set_occurrence_limit(std::size_t) {}
inline void set_slowest_limit(std::size_t) {}
inline void set_warning(bool) {}
inline void flush() {}
inline void watch_end() {}

#else

namespace internal {

using clock = std::chrono::steady_clock;
using time_point = clock::time_point;
using duration = std::chrono::nanoseconds;

struct location {
  const char* file = "";
  int line = 0;
};

struct options {
  mode output_mode = BOTH;
  unit output_unit = MS;
  int precision = 3;
  bool color = true;
  path_style paths = SOURCE_PATH;
  bool show_location = true;
  bool show_split = true;
  bool show_percent = true;
  bool show_rest = true;
  bool show_watch_events = true;
  occurrence_mode occurrences = OCCURRENCE_AUTO;
  std::size_t occurrence_limit = 30;
  std::size_t slowest_limit = 10;
  bool warning = true;
};

struct lap_record {
  std::string parent_label;
  std::size_t parent_occurrence = 0;
  std::string label;
  std::string stat_key;
  duration lap = duration::zero();
  duration split = duration::zero();
  location loc{};
  bool auto_line_label = false;
  std::size_t depth = 0;
};

struct watch_record {
  std::string label;
  std::size_t occurrence = 0;
  duration total = duration::zero();
  location loc{};
  std::vector<lap_record> laps;
  std::vector<std::size_t> children;
  bool has_parent = false;
  bool flushed = false;
  std::size_t depth = 0;
};

struct stat_record {
  std::size_t count = 0;
  duration total = duration::zero();
  duration min_value = duration::max();
  duration max_value = duration::zero();
  std::size_t min_occurrence = 0;
  std::size_t max_occurrence = 0;
  location min_location{};
  location max_location{};
};

struct lap_stat_record {
  std::string key;
  std::string parent_label;
  std::string label;
  stat_record stat;
};

struct active_watch {
  std::string label;
  std::size_t occurrence = 0;
  time_point start;
  time_point last_lap;
  location loc{};
  std::vector<lap_record> laps;
  std::vector<std::size_t> children;
  bool has_parent = false;
  std::size_t depth = 0;
  bool ended = false;
};

struct state {
  options opt;
  std::vector<active_watch*> stack;
  std::vector<watch_record> records;
  std::unordered_map<std::string, std::size_t> occurrence_count;
  std::vector<std::string> scope_order;
  std::unordered_map<std::string, stat_record> scope_stats;
  std::vector<lap_stat_record> lap_stats;
  std::unordered_map<std::string, std::size_t> lap_stat_index;
  bool atexit_registered = false;
};

inline state& get_state() {
  static state s;
  return s;
}

inline std::string to_string_label(const char* s) {
  return s ? std::string(s) : std::string();
}

inline std::string to_string_label(const std::string& s) {
  return s;
}

template <class T>
inline std::string to_string_label(const T& value) {
  std::ostringstream oss;
  oss << value;
  return oss.str();
}

struct watch_label_resolver {
  const char* func;

  explicit watch_label_resolver(const char* f) : func(f) {}

  std::string operator()() const {
    return to_string_label(func);
  }

  template <class T>
  std::string operator()(T&& label) const {
    return to_string_label(std::forward<T>(label));
  }
};

struct lap_spec {
  std::string label;
  bool auto_line = false;
  const char* file = "";
  int line = 0;
};

struct lap_label_resolver {
  const char* file;
  int line;

  lap_label_resolver(const char* f, int l) : file(f), line(l) {}

  lap_spec operator()() const {
    std::ostringstream oss;
    oss << "(line " << line << ")";
    return lap_spec{oss.str(), true, file, line};
  }

  template <class T>
  lap_spec operator()(T&& label) const {
    return lap_spec{to_string_label(std::forward<T>(label)), false, file, line};
  }
};

struct report_resolver {
  void operator()() const;

  template <class T>
  void operator()(T&& label) const;
};

inline bool color_allowed() {
#ifdef CPP_WATCH_NO_COLOR
  return false;
#else
  return get_state().opt.color && std::getenv("NO_COLOR") == nullptr;
#endif
}

inline std::string paint(const char* code, const std::string& s) {
  if (!color_allowed()) return s;
  return std::string(code) + s + "\033[0m";
}

inline std::string tag_watch() {
  return paint("\033[36m", "[watch]");
}

inline std::string tag_watch_end() {
  return paint("\033[36m", "[watch-end]");
}

inline std::string tag_lap() {
  return paint("\033[32m", "[lap]");
}

inline std::string heading(const std::string& s) {
  return paint("\033[33m", s);
}

inline std::string section_header(const std::string& s) {
  return paint("\033[2m", s);
}

inline std::string location_text(location loc) {
  const char* file = loc.file ? loc.file : "";
  std::string path(file);
  if (get_state().opt.paths == FILENAME) {
    const std::size_t slash = path.find_last_of("/\\");
    if (slash != std::string::npos) path = path.substr(slash + 1);
  }
  std::ostringstream oss;
  oss << path << ':' << loc.line;
  return oss.str();
}

inline std::string maybe_location(location loc) {
  const std::string s = location_text(loc);
  return paint("\033[2m", s);
}

inline const char* unit_name(unit u) {
  switch (u) {
    case NS: return "ns";
    case US: return "us";
    case MS: return "ms";
    case S: return "s";
    case AUTO: return "";
  }
  return "";
}

inline unit choose_unit(duration d) {
  if (get_state().opt.output_unit != AUTO) return get_state().opt.output_unit;
  const auto ns = d.count() < 0 ? -d.count() : d.count();
  if (ns < 1000LL) return NS;
  if (ns < 1000LL * 1000LL) return US;
  if (ns < 1000LL * 1000LL * 1000LL) return MS;
  return S;
}

inline double duration_value(duration d, unit u) {
  const double ns = static_cast<double>(d.count());
  switch (u) {
    case NS: return ns;
    case US: return ns / 1000.0;
    case MS: return ns / 1000000.0;
    case S: return ns / 1000000000.0;
    case AUTO: return duration_value(d, choose_unit(d));
  }
  return ns;
}

struct duration_parts {
  std::string number;
  std::string unit;
};

inline duration_parts split_duration(duration d) {
  const unit u = choose_unit(d);
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(get_state().opt.precision)
      << duration_value(d, u);
  return duration_parts{oss.str(), unit_name(u)};
}

inline std::string format_duration_number(duration d) {
  return split_duration(d).number;
}

inline std::string format_duration_unit(duration d) {
  return split_duration(d).unit;
}

inline std::string format_duration_aligned(
    const duration_parts& parts, std::size_t number_width, std::size_t unit_width = 0) {
  std::ostringstream oss;
  oss << std::right << std::setw(static_cast<int>(number_width)) << parts.number
      << ' ' << std::left << std::setw(static_cast<int>(unit_width)) << parts.unit;
  return oss.str();
}

inline std::string format_duration(duration d) {
  const duration_parts parts = split_duration(d);
  return format_duration_aligned(parts, parts.number.size(), parts.unit.size());
}

inline std::string format_signed_duration_aligned(
    duration d, std::size_t signed_number_width) {
  const duration_parts parts = split_duration(d);
  const std::string signed_number = "+" + parts.number;
  const std::size_t width = std::max(signed_number_width, signed_number.size());
  std::ostringstream oss;
  oss << std::right << std::setw(static_cast<int>(width)) << signed_number
      << ' ' << parts.unit;
  return oss.str();
}

inline std::string format_percent(duration part, duration total) {
  const double denom = static_cast<double>(total.count());
  const double pct = denom == 0.0 ? 0.0 : 100.0 * static_cast<double>(part.count()) / denom;
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(1) << std::setw(5) << pct << '%';
  return oss.str();
}

inline std::string format_lap_cell(
    const duration_parts& parts,
    std::size_t number_width,
    std::size_t unit_width,
    duration lap,
    duration total) {
  std::string cell = format_duration_aligned(parts, number_width, unit_width);
  if (get_state().opt.show_percent) {
    cell += " (" + format_percent(lap, total) + ")";
  }
  return cell;
}

inline void warn(const std::string& message) {
  if (get_state().opt.warning) {
    std::cerr << "[cpp-watch warning] " << message << '\n';
  }
}

inline void atexit_flush();

inline void ensure_atexit_registered() {
  state& s = get_state();
  if (!s.atexit_registered) {
    std::atexit(atexit_flush);
    s.atexit_registered = true;
  }
}

inline std::string make_watch_name(const std::string& label, std::size_t occurrence) {
  std::ostringstream oss;
  oss << label << " #" << occurrence;
  return oss.str();
}

inline std::string make_lap_key(const active_watch& w, const lap_spec& spec) {
  std::ostringstream oss;
  oss << w.label << '\x1f';
  if (spec.auto_line) {
    oss << (spec.file ? spec.file : "") << '\x1f' << spec.line;
  } else {
    oss << spec.label;
  }
  return oss.str();
}

inline void add_stat(stat_record& stat, duration value, std::size_t occurrence, location loc) {
  ++stat.count;
  stat.total += value;
  if (value < stat.min_value) {
    stat.min_value = value;
    stat.min_occurrence = occurrence;
    stat.min_location = loc;
  }
  if (value > stat.max_value) {
    stat.max_value = value;
    stat.max_occurrence = occurrence;
    stat.max_location = loc;
  }
}

inline void add_scope_stat(const watch_record& rec) {
  state& s = get_state();
  if (s.scope_stats.find(rec.label) == s.scope_stats.end()) {
    s.scope_order.push_back(rec.label);
  }
  add_stat(s.scope_stats[rec.label], rec.total, rec.occurrence, rec.loc);
}

inline void add_lap_stat(const lap_record& rec) {
  state& s = get_state();
  auto it = s.lap_stat_index.find(rec.stat_key);
  if (it == s.lap_stat_index.end()) {
    const std::size_t index = s.lap_stats.size();
    s.lap_stat_index[rec.stat_key] = index;
    s.lap_stats.push_back(lap_stat_record{rec.stat_key, rec.parent_label, rec.label, stat_record{}});
    it = s.lap_stat_index.find(rec.stat_key);
  }
  add_stat(s.lap_stats[it->second].stat, rec.lap, rec.parent_occurrence, rec.loc);
}

inline void print_immediate_lap(const lap_record& rec) {
  const options& opt = get_state().opt;
  if (opt.output_mode == BUFFERED) return;
  constexpr int lap_label_width = 6;
  constexpr int signed_number_width = 10;
  constexpr int split_time_width = 12;

  std::cerr << std::string((rec.depth + 1) * 2, ' ')
            << tag_lap() << ' '
            << std::left << std::setw(lap_label_width) << rec.label
            << "  "
            << format_signed_duration_aligned(rec.lap, signed_number_width);
  if (opt.show_split) {
    std::cerr << "  (at " << std::right << std::setw(split_time_width)
              << format_duration(rec.split) << ')';
  }
  if (opt.show_location) {
    std::cerr << "  " << maybe_location(rec.loc);
  }
  std::cerr << '\n';
}

inline void print_watch_context(const active_watch& active) {
  const options& opt = get_state().opt;
  if (opt.output_mode == BUFFERED || !opt.show_watch_events) return;

  std::cerr << std::string(active.depth * 2, ' ')
            << tag_watch() << ' '
            << make_watch_name(active.label, active.occurrence);
  if (opt.show_location) {
    std::cerr << "  " << maybe_location(active.loc);
  }
  std::cerr << '\n';
}

inline void print_immediate_watch_end(const watch_record& rec) {
  const options& opt = get_state().opt;
  if (opt.output_mode == BUFFERED || !opt.show_watch_events) return;

  std::cerr << std::string(rec.depth * 2, ' ')
            << tag_watch_end() << ' '
            << make_watch_name(rec.label, rec.occurrence)
            << " end " << format_duration(rec.total) << '\n';
}

inline const char* tree_mid() {
  return "\xE2\x94\x9C\xE2\x94\x80 ";
}

inline const char* tree_last() {
  return "\xE2\x94\x94\xE2\x94\x80 ";
}

inline void print_watch_block(
    const watch_record& rec,
    const std::string& first_prefix = "",
    const std::string& body_prefix = "") {
  const options& opt = get_state().opt;
  std::cerr << first_prefix << tag_watch() << ' ' << make_watch_name(rec.label, rec.occurrence)
            << "  " << format_duration(rec.total);
  if (opt.show_location) std::cerr << "  " << maybe_location(rec.loc);
  std::cerr << '\n';

  if (rec.laps.empty()) return;

  std::vector<lap_record> rows = rec.laps;
  if (opt.show_rest) {
    duration split = rows.empty() ? duration::zero() : rows.back().split;
    duration rest = rec.total - split;
    if (rest < duration::zero()) rest = duration::zero();
    rows.push_back(lap_record{rec.label, rec.occurrence, "(rest)", "", rest, rec.total, location{}, false});
  }

  std::size_t label_width = std::string("label").size();
  std::size_t lap_width = std::string("lap").size();
  std::size_t split_width = std::string("split").size();
  std::size_t lap_number_width = 0;
  std::size_t lap_unit_width = 0;
  std::size_t split_number_width = 0;
  std::size_t split_unit_width = 0;
  std::vector<duration_parts> lap_parts;
  std::vector<duration_parts> split_parts;
  std::vector<std::string> lap_cells;
  std::vector<std::string> split_cells;
  lap_parts.reserve(rows.size());
  split_parts.reserve(rows.size());
  lap_cells.reserve(rows.size());
  split_cells.reserve(rows.size());

  for (const auto& lap : rows) {
    label_width = std::max(label_width, lap.label.size());

    duration_parts lap_text = split_duration(lap.lap);
    lap_number_width = std::max(lap_number_width, lap_text.number.size());
    lap_unit_width = std::max(lap_unit_width, lap_text.unit.size());
    lap_parts.push_back(std::move(lap_text));

    if (opt.show_split) {
      duration_parts split_text = split_duration(lap.split);
      split_number_width = std::max(split_number_width, split_text.number.size());
      split_unit_width = std::max(split_unit_width, split_text.unit.size());
      split_parts.push_back(std::move(split_text));
    }
  }

  for (std::size_t i = 0; i < rows.size(); ++i) {
    std::string lap_cell = format_lap_cell(
        lap_parts[i], lap_number_width, lap_unit_width, rows[i].lap, rec.total);
    lap_width = std::max(lap_width, lap_cell.size());
    lap_cells.push_back(std::move(lap_cell));

    if (opt.show_split) {
      std::string split_cell = format_duration_aligned(
          split_parts[i], split_number_width, split_unit_width);
      split_width = std::max(split_width, split_cell.size());
      split_cells.push_back(std::move(split_cell));
    }
  }

  constexpr std::size_t tree_prefix_width = 3;
  constexpr std::size_t column_gap = 2;
  const std::size_t label_column_width = tree_prefix_width + label_width + column_gap;
  const std::size_t lap_column_width = lap_width + column_gap;
  const std::size_t split_column_width = split_width + column_gap;

  std::cerr << body_prefix << "  " << std::left
            << std::setw(static_cast<int>(label_column_width)) << "label"
            << std::setw(static_cast<int>(lap_column_width)) << "lap";
  if (opt.show_split) {
    std::cerr << std::setw(static_cast<int>(split_column_width)) << "split";
  }
  if (opt.show_location) std::cerr << "location";
  std::cerr << '\n';

  for (std::size_t i = 0; i < rows.size(); ++i) {
    const auto& lap = rows[i];
    const bool last = i + 1 == rows.size();
    std::cerr << body_prefix << "  " << (last ? tree_last() : tree_mid())
              << std::left << std::setw(static_cast<int>(label_width + column_gap)) << lap.label
              << std::setw(static_cast<int>(lap_column_width)) << lap_cells[i];
    if (opt.show_split) {
      std::cerr << std::setw(static_cast<int>(split_column_width)) << split_cells[i];
    }
    if (opt.show_location && lap.label != "(rest)") {
      std::cerr << maybe_location(lap.loc);
    }
    std::cerr << '\n';
  }
}

inline void print_watch_tree(
    std::size_t index,
    const std::string& first_prefix = "",
    const std::string& body_prefix = "") {
  state& s = get_state();
  watch_record& rec = s.records[index];
  rec.flushed = true;
  print_watch_block(rec, first_prefix, body_prefix);

  if (rec.children.empty()) return;

  std::cerr << '\n' << body_prefix << "  nested watches\n";
  for (std::size_t i = 0; i < rec.children.size(); ++i) {
    const bool last = i + 1 == rec.children.size();
    const std::string branch_prefix =
        body_prefix + "  " + (last ? tree_last() : tree_mid());
    const std::string child_body_prefix = body_prefix + "     ";
    print_watch_tree(rec.children[i], branch_prefix, child_body_prefix);
  }
}

inline std::string minmax_text(duration d, std::size_t occurrence) {
  std::ostringstream oss;
  oss << format_duration(d) << " (#" << occurrence << ')';
  return oss.str();
}

inline void print_scope_summary(const std::string& title, const std::vector<std::string>& labels) {
  std::cerr << heading(title) << '\n';
  std::cerr << std::left << std::setw(14) << "label"
            << std::right << std::setw(7) << "count" << "   "
            << std::left << std::setw(13) << "total"
            << std::setw(13) << "avg"
            << std::setw(22) << "min"
            << "max" << '\n';
  for (const auto& label : labels) {
    const stat_record& st = get_state().scope_stats[label];
    const duration avg = st.count == 0 ? duration::zero() : st.total / static_cast<int>(st.count);
    std::cerr << std::left << std::setw(14) << label
              << std::right << std::setw(7) << st.count << "   "
              << std::left << std::setw(13) << format_duration(st.total)
              << std::setw(13) << format_duration(avg)
              << std::setw(22) << minmax_text(st.min_value, st.min_occurrence)
              << minmax_text(st.max_value, st.max_occurrence) << '\n';
  }
  std::cerr << '\n';
}

inline void print_lap_summary(const std::string& title, const std::vector<std::size_t>& indexes, bool include_watch) {
  std::cerr << heading(title) << '\n';
  if (include_watch) std::cerr << std::left << std::setw(14) << "watch";
  std::cerr << std::left << std::setw(14) << "lap"
            << std::right << std::setw(7) << "count" << "   "
            << std::left << std::setw(13) << "total"
            << std::setw(13) << "avg"
            << std::setw(22) << "min"
            << "max" << '\n';
  for (const auto index : indexes) {
    const lap_stat_record& row = get_state().lap_stats[index];
    const stat_record& st = row.stat;
    const duration avg = st.count == 0 ? duration::zero() : st.total / static_cast<int>(st.count);
    if (include_watch) std::cerr << std::left << std::setw(14) << row.parent_label;
    std::cerr << std::left << std::setw(14) << row.label
              << std::right << std::setw(7) << st.count << "   "
              << std::left << std::setw(13) << format_duration(st.total)
              << std::setw(13) << format_duration(avg)
              << std::setw(22) << minmax_text(st.min_value, st.min_occurrence)
              << minmax_text(st.max_value, st.max_occurrence) << '\n';
  }
  std::cerr << '\n';
}

inline void print_occurrences(const std::string& label) {
  const state& s = get_state();
  if (s.opt.occurrences == OCCURRENCE_OFF) return;

  std::vector<const watch_record*> rows;
  for (const auto& rec : s.records) {
    if (rec.label == label) rows.push_back(&rec);
  }
  if (rows.empty()) return;

  bool slowest = false;
  if (s.opt.occurrences == OCCURRENCE_SLOWEST) slowest = true;
  if (s.opt.occurrences == OCCURRENCE_AUTO && rows.size() > s.opt.occurrence_limit) slowest = true;
  if (slowest) {
    std::sort(rows.begin(), rows.end(), [](const watch_record* a, const watch_record* b) {
      return a->total > b->total;
    });
    if (rows.size() > s.opt.slowest_limit) rows.resize(s.opt.slowest_limit);
  }

  std::cerr << heading(slowest ? "========== cpp-watch slowest occurrences: " + label + " =========="
                              : "========== cpp-watch occurrences: " + label + " ==========")
            << '\n';
  std::cerr << std::left << std::setw(7) << "#"
            << std::setw(13) << "time";
  if (s.opt.show_location) std::cerr << "location";
  std::cerr << '\n';
  for (const auto* rec : rows) {
    std::cerr << std::left << std::setw(7) << rec->occurrence
              << std::setw(13) << format_duration(rec->total);
    if (s.opt.show_location) std::cerr << maybe_location(rec->loc);
    std::cerr << '\n';
  }
  std::cerr << '\n';
}

inline void report_all() {
  state& s = get_state();
  if (s.records.empty()) return;

  std::cerr << section_header("--- cpp-watch report ---") << '\n';
  print_scope_summary("========== cpp-watch scope summary ==========", s.scope_order);
  std::vector<std::size_t> lap_indexes;
  for (std::size_t i = 0; i < s.lap_stats.size(); ++i) lap_indexes.push_back(i);
  print_lap_summary("========== cpp-watch lap summary ==========", lap_indexes, true);
}

inline void report_label(const std::string& label) {
  state& s = get_state();
  const bool has_scope = s.scope_stats.find(label) != s.scope_stats.end();
  std::vector<std::size_t> lap_indexes;
  for (std::size_t i = 0; i < s.lap_stats.size(); ++i) {
    if ((has_scope && s.lap_stats[i].parent_label == label) ||
        (!has_scope && s.lap_stats[i].label == label)) {
      lap_indexes.push_back(i);
    }
  }

  if (!has_scope && lap_indexes.empty()) {
    warn("no records found for label \"" + label + "\"");
    return;
  }

  std::cerr << section_header("--- cpp-watch report ---") << '\n';
  if (has_scope) {
    print_scope_summary("========== cpp-watch scope summary: " + label + " ==========", std::vector<std::string>{label});
    print_lap_summary("========== cpp-watch lap summary: " + label + " ==========", lap_indexes, false);
    print_occurrences(label);
  } else {
    print_lap_summary("========== cpp-watch lap summary: " + label + " ==========", lap_indexes, true);
  }
}

inline void report_resolver::operator()() const {
  report_all();
}

template <class T>
inline void report_resolver::operator()(T&& label) const {
  report_label(to_string_label(std::forward<T>(label)));
}

inline void lap(lap_spec spec, const char* file, int line) {
  ensure_atexit_registered();
  state& s = get_state();
  if (s.stack.empty()) {
    warn("wlap(\"" + spec.label + "\") called without active watch at " + location_text(location{file, line}));
    return;
  }

  active_watch& w = *s.stack.back();
  const time_point now = clock::now();
  lap_record rec;
  rec.parent_label = w.label;
  rec.parent_occurrence = w.occurrence;
  rec.stat_key = make_lap_key(w, spec);
  rec.label = std::move(spec.label);
  rec.lap = std::chrono::duration_cast<duration>(now - w.last_lap);
  rec.split = std::chrono::duration_cast<duration>(now - w.start);
  rec.loc = location{file, line};
  rec.auto_line_label = spec.auto_line;
  rec.depth = w.depth;
  w.last_lap = now;
  w.laps.push_back(rec);
  add_lap_stat(rec);
  print_immediate_lap(rec);
}

inline void finish_watch(active_watch& active, time_point now) {
  if (active.ended) return;
  active.ended = true;

  state& s = get_state();
  if (!s.stack.empty() && s.stack.back() == &active) {
    s.stack.pop_back();
  } else {
    auto it = std::find(s.stack.begin(), s.stack.end(), &active);
    if (it != s.stack.end()) {
      s.stack.erase(it);
      warn("watch stack was not unwound in LIFO order");
    }
  }

  watch_record rec;
  rec.label = active.label;
  rec.occurrence = active.occurrence;
  rec.total = std::chrono::duration_cast<duration>(now - active.start);
  rec.loc = active.loc;
  rec.laps = std::move(active.laps);
  rec.children = std::move(active.children);
  rec.has_parent = active.has_parent;
  rec.depth = active.depth;
  add_scope_stat(rec);
  print_immediate_watch_end(rec);
  const std::size_t record_index = s.records.size();
  s.records.push_back(std::move(rec));
  if (active.has_parent && !s.stack.empty()) {
    s.stack.back()->children.push_back(record_index);
  }
}

inline void watch_end(const char* file, int line) {
  state& s = get_state();
  if (s.stack.empty()) {
    warn("watch_end() called without active watch at " + location_text(location{file, line}));
    return;
  }

  finish_watch(*s.stack.back(), clock::now());
}

class scope_timer {
 public:
  scope_timer(std::string label, const char* file, int line) : active_() {
    ensure_atexit_registered();
    state& s = get_state();
    active_.label = std::move(label);
    active_.occurrence = ++s.occurrence_count[active_.label];
    active_.start = clock::now();
    active_.last_lap = active_.start;
    active_.loc = location{file, line};
    active_.has_parent = !s.stack.empty();
    active_.depth = s.stack.size();
    s.stack.push_back(&active_);
    print_watch_context(active_);
  }

  scope_timer(const scope_timer&) = delete;
  scope_timer& operator=(const scope_timer&) = delete;

  ~scope_timer() {
    finish_watch(active_, clock::now());
  }

 private:
  active_watch active_;
};

}  // namespace internal

inline void set_mode(mode value) {
  internal::get_state().opt.output_mode = value;
}

inline void set_unit(unit value) {
  internal::get_state().opt.output_unit = value;
}

inline void set_precision(int value) {
  internal::get_state().opt.precision = value < 0 ? 0 : value;
}

inline void set_color(bool value) {
  internal::get_state().opt.color = value;
}

inline void set_path_style(path_style value) {
  internal::get_state().opt.paths = value;
}

inline void set_show_location(bool value) {
  internal::get_state().opt.show_location = value;
}

inline void set_show_split(bool value) {
  internal::get_state().opt.show_split = value;
}

inline void set_show_percent(bool value) {
  internal::get_state().opt.show_percent = value;
}

inline void set_show_rest(bool value) {
  internal::get_state().opt.show_rest = value;
}

inline void set_show_watch_events(bool value) {
  internal::get_state().opt.show_watch_events = value;
}

inline void set_occurrence_mode(occurrence_mode value) {
  internal::get_state().opt.occurrences = value;
}

inline void set_occurrence_limit(std::size_t value) {
  internal::get_state().opt.occurrence_limit = value;
}

inline void set_slowest_limit(std::size_t value) {
  internal::get_state().opt.slowest_limit = value;
}

inline void set_warning(bool value) {
  internal::get_state().opt.warning = value;
}

inline void flush() {
  internal::state& s = internal::get_state();
  if (s.opt.output_mode == IMMEDIATE) return;

  bool has_unflushed_root = false;
  for (const auto& rec : s.records) {
    if (!rec.has_parent && !rec.flushed) {
      has_unflushed_root = true;
      break;
    }
  }
  if (!has_unflushed_root) return;

  std::cerr << internal::section_header("--- cpp-watch timeline ---") << '\n';
  for (std::size_t i = 0; i < s.records.size(); ++i) {
    if (!s.records[i].has_parent && !s.records[i].flushed) {
      internal::print_watch_tree(i);
    }
  }
}

inline void reset() {
  internal::state& s = internal::get_state();
  if (!s.stack.empty()) {
    std::ostringstream oss;
    oss << "wreset() called while " << s.stack.size() << " watch scope"
        << (s.stack.size() == 1 ? " is" : "s are") << " still active";
    internal::warn(oss.str());
    return;
  }
  const internal::options opt = s.opt;
  const bool registered = s.atexit_registered;
  s = internal::state{};
  s.opt = opt;
  s.atexit_registered = registered;
}

namespace internal {

inline void atexit_flush() {
  cpp_watch::flush();
}

}  // namespace internal

#endif  // CPP_WATCH_DISABLE

}  // namespace cpp_watch

#ifdef CPP_WATCH_DISABLE
#define watch(...) ((void)0)
#define wlap(...) ((void)0)
#define wreport(...) ((void)0)
#define wreset() ((void)0)
#define watch_end() ((void)0)
#else
#define CPP_WATCH_CONCAT_INNER(a, b) a##b
#define CPP_WATCH_CONCAT(a, b) CPP_WATCH_CONCAT_INNER(a, b)
#ifdef __COUNTER__
#define CPP_WATCH_UNIQUE_NAME(prefix) CPP_WATCH_CONCAT(prefix, __COUNTER__)
#else
#define CPP_WATCH_UNIQUE_NAME(prefix) CPP_WATCH_CONCAT(prefix, __LINE__)
#endif
#define watch(...) \
  ::cpp_watch::internal::scope_timer CPP_WATCH_UNIQUE_NAME(_cpp_watch_scope_)( \
      ::cpp_watch::internal::watch_label_resolver(__func__)(__VA_ARGS__), __FILE__, __LINE__)
#define wlap(...) \
  ::cpp_watch::internal::lap( \
      ::cpp_watch::internal::lap_label_resolver(__FILE__, __LINE__)(__VA_ARGS__), __FILE__, __LINE__)
#define wreport(...) ::cpp_watch::internal::report_resolver()(__VA_ARGS__)
#define wreset() ::cpp_watch::reset()
#define watch_end() ::cpp_watch::internal::watch_end(__FILE__, __LINE__)
#endif

#endif  // CPP_WATCH_HPP
