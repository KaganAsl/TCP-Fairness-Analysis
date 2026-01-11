#include "throughput_logger.h"

#include <iomanip>
#include <sstream>

namespace anp {
    void ThroughputLogger::DoWriteHeader() {
        m_writer->WriteHeader({"time_s", "flow", "rx_bytes_total", "rx_mbps_interval"});
    }

    void ThroughputLogger::DoSampleAndLog() {
        double t = ns3::Simulator::Now().GetSeconds();
        uint64_t total = m_sink->GetTotalRx();
        uint64_t delta = total - m_lastRxBytes;
        m_lastRxBytes = total;

        double mbps = (delta * 8.0) / m_interval.GetSeconds() / 1e6;

        std::ostringstream ts, tot, mb;
        ts << std::fixed << std::setprecision(6) << t;
        tot << total;
        mb << std::fixed << std::setprecision(6) << mbps;

        m_writer->WriteRow({ts.str(), m_flowName, tot.str(), mb.str()});
    }
}