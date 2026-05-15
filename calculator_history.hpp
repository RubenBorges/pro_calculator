#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <optional>
#include <functional>
#include <concepts>

// Sourcing your production numeric wrapper
#include "runtime_numeric.hpp"

// Metaprogramming concept to ensure extensible custom serialization formats
template <typename T>
concept HistoryExporter = requires(T exporter, const std::string& expr, const RuntimeNumeric& res) {
    { exporter.format_entry(expr, res) } -> std::same_as<std::string>;
};

struct HistoryEntry {
    std::string expression;
    RuntimeNumeric result;
    std::chrono::system_clock::time_point timestamp;
    std::string execution_status; // e.g., "SUCCESS", "DIVISION_BY_ZERO", "SYNTAX_ERROR"
};

class CalculatorHistory {
private:
    std::vector<HistoryEntry> buffer;
    size_t capacity_limit;

public:
    // API Rule: Explicit initialization bounds prevents unbounded memory consumption
    explicit CalculatorHistory(size_t max_capacity = 1000) noexcept 
        : capacity_limit(max_capacity) {
        buffer.reserve(max_capacity);
    }

    // Core Writing API
    void record(std::string expression, const RuntimeNumeric& result, std::string status = "SUCCESS") {
        if (buffer.size() >= capacity_limit) {
            buffer.erase(buffer.begin()); // FIFO eviction policy
        }
        buffer.push_back({
            std::move(expression),
            result,
            std::chrono::system_clock::now(),
            std::move(status)
        });
    }

    // Accessors
    [[nodiscard]] const std::vector<HistoryEntry>& get_all() const noexcept { return buffer; }
    
    [[nodiscard]] std::optional<HistoryEntry> get_last() const noexcept {
        if (buffer.empty()) return std::nullopt;
        return buffer.back();
    }

    [[nodiscard]] size_t size() const noexcept { return buffer.size(); }
    
    void clear() noexcept { buffer.clear(); }

    // Advanced Data Filtering Engine (Open for Extensions via Functional Predicates)
    [[nodiscard]] std::vector<HistoryEntry> filter(std::function<bool(const HistoryEntry&)> predicate) const {
        std::vector<HistoryEntry> filtered_results;
        for (const auto& entry : buffer) {
            if (predicate(entry)) {
                filtered_results.push_back(entry);
            }
        }
        return filtered_results;
    }

    // Extensible Output Pipeline using C++20 Policy Concepts
    template <HistoryExporter Exporter>
    [[nodiscard]] std::vector<std::string> export_data(Exporter&& exporter) const {
        std::vector<std::string> formatted_output;
        formatted_output.reserve(buffer.size());
        for (const auto& entry : buffer) {
            formatted_output.push_back(exporter.format_entry(entry.expression, entry.result));
        }
        return formatted_output;
    }
};
