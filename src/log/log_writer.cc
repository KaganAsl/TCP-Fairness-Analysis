#include "log_writer.h"

#include <iostream>
#include <sstream>

namespace anp {
    static std::string JoinCsv(const std::vector<std::string>& fields) {
        std::ostringstream oss;
        for (size_t i = 0; i < fields.size(); ++i) {
            std::string f = fields[i];
            bool needQuotes = (f.find(',') != std::string::npos) || (f.find('"') != std::string::npos);
            if (needQuotes) {
                std::string escaped;
                escaped.reserve(f.size());
                for (char c : f) {
                    if (c == '"') {
                        escaped.push_back(c);
                    }
                    escaped.push_back(c);
                }
                oss << "\"" << escaped << "\"";
            } else {
                oss << f;
            }
            if (i + 1 < fields.size()) {
                oss << ",";
            }
        }
        return oss.str();
    }

    LogWriter::LogWriter(const LogConfig& cfg) : m_cfg(cfg) {
        EnsureOpen();
    }

    LogWriter::~LogWriter() {
        if (m_file && m_file->is_open()) {
            m_file->flush();
            m_file->close();
        }
    }

    void LogWriter::EnsureOpen() {
        if (m_out != nullptr) {
            return;
        }

        if (m_cfg.mode == OutputMode::STDOUT) {
            m_out = &std::cout;
            return;
        }

        m_file = std::make_unique<std::ofstream>(m_cfg.filePath, std::ios::out | std::ios::trunc);
        if (!m_file->is_open()) {
            m_out = &std::cout;
            return;
        }
        m_out = m_file.get();
    }

    std::ostream& LogWriter::Stream() {
        EnsureOpen();
        return *m_out;
    }

    void LogWriter::WriteHeader(const std::vector<std::string>& cols) {
        if (m_headerWritten) {
            return;
        }

        if (m_cfg.csv) {
            Stream() << JoinCsv(cols) << "\n";
        } else {
            Stream() << "Header";
            for (const auto& c : cols) {
                Stream() << " " << c;
            }
            Stream() << "\n";
        }

        if (m_cfg.flushEachLine) {
            Stream().flush();
        }

        m_headerWritten = true;
    }

    void LogWriter::WriteRow(const std::vector<std::string>& fields) {
        if (m_cfg.csv) {
            Stream() << JoinCsv(fields) << "\n";
        }
        else {
            Stream() << "ROW:";
            for (const auto& f : fields) {
                Stream() << " " << f;
            }
            Stream() << "\n";
        }
        if (m_cfg.flushEachLine) {
            Stream().flush();
        }
    }

    void LogWriter::WriteLine(const std::string& line) {
        Stream() << line << "\n";
        if (m_cfg.flushEachLine) {
            Stream().flush();
        }
    }
}