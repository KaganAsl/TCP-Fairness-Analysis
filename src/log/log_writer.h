#pragma once

#include <fstream>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace anp {
    enum class OutputMode {
        STDOUT,
        FILE
    };

    struct LogConfig {
        OutputMode mode = OutputMode::STDOUT;
        std::string filePath;
        bool csv = true;
        bool flushEachLine = true;
    };

    class LogWriter {
    public:
        explicit LogWriter(const LogConfig& cfg);
        ~LogWriter();

        // Headers
        void WriteHeader(const std::vector<std::string>& cols);

        // Record
        void WriteRow(const std::vector<std::string>& fields);

        // Line
        void WriteLine(const std::string& line);

        std::ostream& Stream();

    private:
        void EnsureOpen();

        LogConfig m_cfg;
        std::unique_ptr<std::ofstream> m_file;
        std::ostream* m_out = nullptr;
        bool m_headerWritten = false;
    };
}