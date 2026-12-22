#include "report/reporter.hpp"
#include "report/styles.hpp"
#include "core/json_io.hpp"
#include <xlsxwriter.h>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <filesystem>

namespace regtech {

namespace {

struct Formats {
    lxw_format* header;
    lxw_format* title;
    lxw_format* bold;
    lxw_format* bold12;
    lxw_format* center;
    lxw_format* right_align;
    lxw_format* wrap;
    lxw_format* thin_border;
    lxw_format* crit_fill;
    lxw_format* major_fill;
    lxw_format* minor_fill;
    lxw_format* valid_fill;
    lxw_format* invalid_fill;
    lxw_format* bold_underline;
    lxw_format* header_border;
    lxw_format* wrap_border;
    lxw_format* crit_border;
    lxw_format* major_border;
    lxw_format* minor_border;
    lxw_format* valid_border;
    lxw_format* invalid_border;
};

Formats create_formats(lxw_workbook* wb) {
    Formats f{};

    f.header = workbook_add_format(wb);
    format_set_bold(f.header);
    format_set_font_color(f.header, colors::HEADER_FG);
    format_set_bg_color(f.header, colors::HEADER_BG);
    format_set_align(f.header, LXW_ALIGN_CENTER);
    format_set_align(f.header, LXW_ALIGN_VERTICAL_CENTER);

    f.title = workbook_add_format(wb);
    format_set_bold(f.title);
    format_set_font_size(f.title, 20);

    f.bold = workbook_add_format(wb);
    format_set_bold(f.bold);

    f.bold12 = workbook_add_format(wb);
    format_set_bold(f.bold12);
    format_set_font_size(f.bold12, 12);

    f.center = workbook_add_format(wb);
    format_set_align(f.center, LXW_ALIGN_CENTER);
    format_set_align(f.center, LXW_ALIGN_VERTICAL_CENTER);

    f.right_align = workbook_add_format(wb);
    format_set_align(f.right_align, LXW_ALIGN_RIGHT);

    f.wrap = workbook_add_format(wb);
    format_set_text_wrap(f.wrap);
    format_set_align(f.wrap, LXW_ALIGN_VERTICAL_CENTER);

    f.thin_border = workbook_add_format(wb);
    format_set_border(f.thin_border, LXW_BORDER_THIN);

    f.crit_fill = workbook_add_format(wb);
    format_set_bg_color(f.crit_fill, colors::CRITICAL_BG);
    format_set_font_color(f.crit_fill, colors::CRITICAL_FG);

    f.major_fill = workbook_add_format(wb);
    format_set_bg_color(f.major_fill, colors::MAJOR_BG);
    format_set_font_color(f.major_fill, colors::MAJOR_FG);

    f.minor_fill = workbook_add_format(wb);
    format_set_bg_color(f.minor_fill, colors::MINOR_BG);
    format_set_font_color(f.minor_fill, colors::MINOR_FG);

    f.valid_fill = workbook_add_format(wb);
    format_set_bg_color(f.valid_fill, colors::VALID_BG);
    format_set_font_color(f.valid_fill, colors::VALID_FG);

    f.invalid_fill = workbook_add_format(wb);
    format_set_bg_color(f.invalid_fill, colors::INVALID_BG);
    format_set_font_color(f.invalid_fill, colors::INVALID_FG);

    f.bold_underline = workbook_add_format(wb);
    format_set_bold(f.bold_underline);
    format_set_underline(f.bold_underline, LXW_UNDERLINE_SINGLE);

    // Border variants
    f.header_border = workbook_add_format(wb);
    format_set_bold(f.header_border);
    format_set_font_color(f.header_border, colors::HEADER_FG);
    format_set_bg_color(f.header_border, colors::HEADER_BG);
    format_set_align(f.header_border, LXW_ALIGN_CENTER);
    format_set_align(f.header_border, LXW_ALIGN_VERTICAL_CENTER);
    format_set_border(f.header_border, LXW_BORDER_THIN);

    f.wrap_border = workbook_add_format(wb);
    format_set_text_wrap(f.wrap_border);
    format_set_align(f.wrap_border, LXW_ALIGN_VERTICAL_CENTER);
    format_set_border(f.wrap_border, LXW_BORDER_THIN);

    f.crit_border = workbook_add_format(wb);
    format_set_bg_color(f.crit_border, colors::CRITICAL_BG);
    format_set_font_color(f.crit_border, colors::CRITICAL_FG);
    format_set_border(f.crit_border, LXW_BORDER_THIN);

    f.major_border = workbook_add_format(wb);
    format_set_bg_color(f.major_border, colors::MAJOR_BG);
    format_set_font_color(f.major_border, colors::MAJOR_FG);
    format_set_border(f.major_border, LXW_BORDER_THIN);

    f.minor_border = workbook_add_format(wb);
    format_set_bg_color(f.minor_border, colors::MINOR_BG);
    format_set_font_color(f.minor_border, colors::MINOR_FG);
    format_set_border(f.minor_border, LXW_BORDER_THIN);

    f.valid_border = workbook_add_format(wb);
    format_set_bg_color(f.valid_border, colors::VALID_BG);
    format_set_font_color(f.valid_border, colors::VALID_FG);
    format_set_border(f.valid_border, LXW_BORDER_THIN);

    f.invalid_border = workbook_add_format(wb);
    format_set_bg_color(f.invalid_border, colors::INVALID_BG);
    format_set_font_color(f.invalid_border, colors::INVALID_FG);
    format_set_border(f.invalid_border, LXW_BORDER_THIN);

    return f;
}

void create_summary_sheet(lxw_workbook* wb, const ordered_json& summary, const Formats& fmt) {
    lxw_worksheet* ws = workbook_add_worksheet(wb, "Compliance Dashboard");

    // Column widths
    worksheet_set_column(ws, 1, 1, 25, NULL); // B
    worksheet_set_column(ws, 2, 2, 15, NULL); // C
    worksheet_set_column(ws, 4, 4, 15, NULL); // E
    worksheet_set_column(ws, 5, 5, 10, NULL); // F

    // Title
    worksheet_write_string(ws, 1, 1, "MiFID II Validation Dashboard", fmt.title);

    // Key Metrics
    struct Metric { const char* label; std::string value; };
    std::vector<Metric> metrics = {
        {"Total Transactions", std::to_string(summary["total_transactions"].get<int>())},
        {"Valid Trades", std::to_string(summary["valid"].get<int>())},
        {"Invalid Trades", std::to_string(summary["invalid"].get<int>())},
        {"Compliance Rate", std::to_string(summary["validation_rate_pct"].get<double>()) + "%"},
    };

    // Clean up percentage display
    if (metrics[3].value.find('.') != std::string::npos) {
        // Remove trailing zeros
        auto& s = metrics[3].value;
        auto pct_pos = s.find('%');
        std::string num = s.substr(0, pct_pos);
        while (num.size() > 1 && num.back() == '0') num.pop_back();
        if (num.back() == '.') num.pop_back();
        metrics[3].value = num + "%";
    }

    for (size_t i = 0; i < metrics.size(); i++) {
        int row = 4 + static_cast<int>(i); // rows 4-7 (0-indexed)
        worksheet_write_string(ws, row, 1, metrics[i].label, fmt.bold);
        worksheet_write_string(ws, row, 2, metrics[i].value.c_str(), fmt.right_align);
    }

    // Severity Breakdown
    worksheet_write_string(ws, 9, 1, "Risk Severity Breakdown", fmt.bold12);

    auto sev = summary["severity_breakdown"];
    int crit_count = sev["Critical"].get<int>();
    int major_count = sev["Major"].get<int>();
    int minor_count = sev["Minor"].get<int>();

    worksheet_write_string(ws, 10, 1, "Critical Failures", NULL);
    worksheet_write_number(ws, 10, 2, crit_count, fmt.crit_fill);

    worksheet_write_string(ws, 11, 1, "Major Issues", NULL);
    worksheet_write_number(ws, 11, 2, major_count, fmt.major_fill);

    worksheet_write_string(ws, 12, 1, "Minor Warnings", NULL);
    worksheet_write_number(ws, 12, 2, minor_count, fmt.minor_fill);

    // Top Errors Table
    worksheet_write_string(ws, 4, 4, "Top 5 Validation Violations", fmt.bold12);
    worksheet_write_string(ws, 5, 4, "Rule ID", fmt.header);
    worksheet_write_string(ws, 5, 5, "Count", fmt.header);

    if (summary.contains("top_errors")) {
        int i = 0;
        for (const auto& err : summary["top_errors"]) {
            worksheet_write_string(ws, 6 + i, 4,
                                    err["rule_id"].get<std::string>().c_str(), NULL);
            worksheet_write_number(ws, 6 + i, 5,
                                    err["count"].get<int>(), NULL);
            i++;
        }
    }
}

void create_risk_insight_sheet(lxw_workbook* wb, const std::vector<ValidationResult>& results,
                                const Formats& fmt) {
    lxw_worksheet* ws = workbook_add_worksheet(wb, "Risk Insight");

    worksheet_set_column(ws, 0, 0, 20, NULL); // A
    worksheet_set_column(ws, 1, 1, 15, NULL); // B
    worksheet_set_column(ws, 2, 2, 40, NULL); // C
    worksheet_set_column(ws, 3, 3, 50, NULL); // D

    lxw_format* title14 = workbook_add_format(wb);
    format_set_bold(title14);
    format_set_font_size(title14, 14);

    worksheet_write_string(ws, 0, 0, "High Risk Transactions (Critical Severity)", title14);

    const char* headers[] = {"Transaction ID", "Instrument", "Error Message", "AI Explanation"};
    for (int col = 0; col < 4; col++) {
        worksheet_write_string(ws, 2, col, headers[col], fmt.header);
    }

    int row = 3;
    for (const auto& res : results) {
        if (res.status != "Invalid") continue;

        for (const auto& err : res.errors) {
            if (err.severity != "Critical") continue;

            worksheet_write_string(ws, row, 0,
                get_field(res.transaction, "TransactionID").c_str(), fmt.thin_border);
            worksheet_write_string(ws, row, 1,
                get_field(res.transaction, "InstrumentType").c_str(), fmt.thin_border);
            worksheet_write_string(ws, row, 2, err.message.c_str(), fmt.wrap_border);
            worksheet_write_string(ws, row, 3, err.ai_explanation.c_str(), fmt.wrap_border);
            row++;
        }
    }
}

void create_details_sheet(lxw_workbook* wb, const std::vector<ValidationResult>& results,
                           const Formats& fmt) {
    lxw_worksheet* ws = workbook_add_worksheet(wb, "Transaction Details");

    worksheet_set_column(ws, 0, 0, 15, NULL); // A - TransactionID
    worksheet_set_column(ws, 8, 8, 10, NULL); // I - Status
    worksheet_set_column(ws, 9, 9, 12, NULL); // J - Max Severity
    worksheet_set_column(ws, 10, 10, 40, NULL); // K - Primary Error
    worksheet_set_column(ws, 11, 11, 50, NULL); // L - AI Explanation

    const char* headers[] = {
        "Transaction ID", "Trade Date", "Instrument Type", "ISIN",
        "Buy/Sell", "Quantity", "Price", "Currency", "Status",
        "Max Severity", "Primary Error", "AI Explanation"
    };
    for (int col = 0; col < 12; col++) {
        worksheet_write_string(ws, 0, col, headers[col], fmt.header_border);
    }

    for (size_t i = 0; i < results.size(); i++) {
        int row = static_cast<int>(i) + 1;
        const auto& res = results[i];
        const auto& txn = res.transaction;

        std::string primary_error;
        std::string ai_explanation;
        std::string max_severity;

        if (!res.errors.empty()) {
            // Sort by severity priority
            auto sorted_errors = res.errors;
            std::sort(sorted_errors.begin(), sorted_errors.end(),
                [](const ValidationError& a, const ValidationError& b) {
                    auto sev_rank = [](const std::string& s) -> int {
                        if (s == "Critical") return 3;
                        if (s == "Major") return 2;
                        if (s == "Minor") return 1;
                        return 0;
                    };
                    return sev_rank(a.severity) > sev_rank(b.severity);
                });

            primary_error = sorted_errors[0].message;
            max_severity = sorted_errors[0].severity.empty() ? "Major" : sorted_errors[0].severity;
            ai_explanation = sorted_errors[0].ai_explanation;

            if (res.errors.size() > 1) {
                primary_error = "[" + max_severity + "] " + primary_error +
                    " (+" + std::to_string(res.errors.size() - 1) + " others)";
            }
        }

        std::string fields[] = {
            get_field(txn, "TransactionID"),
            get_field(txn, "TradeDate"),
            get_field(txn, "InstrumentType"),
            get_field(txn, "ISIN"),
            get_field(txn, "BuySell"),
            get_field(txn, "Quantity"),
            get_field(txn, "Price"),
            get_field(txn, "Currency"),
            res.status,
            max_severity,
            primary_error,
            ai_explanation
        };

        for (int col = 0; col < 12; col++) {
            lxw_format* cell_fmt = fmt.thin_border;

            // Status formatting (col 8)
            if (col == 8) {
                cell_fmt = (fields[col] == "Valid") ? fmt.valid_border : fmt.invalid_border;
            }
            // Severity formatting (col 9)
            else if (col == 9) {
                if (fields[col] == "Critical") cell_fmt = fmt.crit_border;
                else if (fields[col] == "Major") cell_fmt = fmt.major_border;
                else if (fields[col] == "Minor") cell_fmt = fmt.minor_border;
            }
            // Wrap text for error/explanation columns
            else if (col == 10 || col == 11) {
                cell_fmt = fmt.wrap_border;
            }

            worksheet_write_string(ws, row, col, fields[col].c_str(), cell_fmt);
        }
    }

    // Auto-filter
    worksheet_autofilter(ws, 0, 0, static_cast<int>(results.size()), 11);
}

void create_error_breakdown_sheet(lxw_workbook* wb, const std::vector<ValidationResult>& results,
                                   const Formats& fmt) {
    lxw_worksheet* ws = workbook_add_worksheet(wb, "Error Analysis");

    worksheet_set_column(ws, 0, 0, 20, NULL); // A
    worksheet_set_column(ws, 1, 1, 15, NULL); // B
    worksheet_set_column(ws, 2, 2, 10, NULL); // C

    lxw_format* title14 = workbook_add_format(wb);
    format_set_bold(title14);
    format_set_font_size(title14, 14);

    worksheet_write_string(ws, 0, 0, "Error Breakdown by Instrument Type", title14);

    // Group errors by InstrumentType
    std::unordered_map<std::string, std::unordered_map<std::string, int>> analysis;
    for (const auto& res : results) {
        if (res.status != "Invalid") continue;
        std::string itype = get_field(res.transaction, "InstrumentType");
        if (itype.empty()) itype = "Unknown";

        for (const auto& err : res.errors) {
            analysis[itype][err.rule_id]++;
        }
    }

    int row = 2;
    for (const auto& [itype, errors] : analysis) {
        worksheet_write_string(ws, row, 0, itype.c_str(), fmt.bold);
        row++;

        worksheet_write_string(ws, row, 1, "Rule ID", fmt.bold_underline);
        worksheet_write_string(ws, row, 2, "Count", fmt.bold_underline);
        row++;

        // Sort errors by count descending
        std::vector<std::pair<std::string, int>> sorted_errors(errors.begin(), errors.end());
        std::sort(sorted_errors.begin(), sorted_errors.end(),
                  [](const auto& a, const auto& b) { return a.second > b.second; });

        for (const auto& [rule, count] : sorted_errors) {
            worksheet_write_string(ws, row, 1, rule.c_str(), NULL);
            worksheet_write_number(ws, row, 2, count, NULL);
            row++;
        }

        row++; // Spacer
    }
}

} // anonymous namespace

void generate_report(const ReporterConfig& config) {
    auto data = load_validation_json(config.input);

    // Create parent directory
    std::filesystem::path out_path(config.output);
    if (out_path.has_parent_path()) {
        std::filesystem::create_directories(out_path.parent_path());
    }

    lxw_workbook* wb = workbook_new(config.output.c_str());
    Formats fmt = create_formats(wb);

    create_summary_sheet(wb, data.summary_json, fmt);
    create_risk_insight_sheet(wb, data.results, fmt);
    create_details_sheet(wb, data.results, fmt);
    create_error_breakdown_sheet(wb, data.results, fmt);

    workbook_close(wb);
    std::cout << "Report generated successfully: " << config.output << "\n";
}

} // namespace regtech
