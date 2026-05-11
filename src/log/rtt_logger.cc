#include "rtt_logger.h"

#include <iomanip>
#include <sstream>

namespace anp {
    RttLogger::RttLogger(std::shared_ptr<LogWriter> writer, uint32_t senderNodeId, std::string flowName, bool connectAllSockets) 
        : m_writer(std::move(writer)), m_senderNodeId(senderNodeId), m_flowName(std::move(flowName)), m_connectAllSockets(connectAllSockets) {}

    void RttLogger::WriteHeaderOnce() {
        if (m_headerWritten) {
            return;
        }

        m_writer->WriteHeader({"time_s", "flow", "rtt_ms"});
        m_headerWritten = true;
    }

    void RttLogger::OnRttChange(ns3::Time oldRtt, ns3::Time newRtt) {
        if (newRtt.IsZero()) {
            return;
        }
        
        WriteHeaderOnce();

        const double t = ns3::Simulator::Now().GetSeconds();
        const double rttMs = newRtt.GetMilliSeconds();

        std::ostringstream ts, rttStr;
        ts << std::fixed << std::setprecision(6) << t;
        rttStr << std::fixed << std::setprecision(3) << rttMs;
        m_writer->WriteRow({ts.str(), m_flowName, rttStr.str()});
    }

    void RttLogger::Attach() {
        std::ostringstream path;

        if (m_connectAllSockets) {
            path << "/NodeList/" << m_senderNodeId << "/$ns3::TcpL4Protocol/SocketList/*/RTT";
        } else {
            path << "/NodeList/" << m_senderNodeId << "/$ns3::TcpL4Protocol/SocketList/0/RTT";
        }

        ns3::Config::ConnectWithoutContext(path.str(), ns3::MakeCallback(&RttLogger::OnRttChange, this));
    }

    void RttLogger::AttachAt(ns3::Time time) {
        ns3::Simulator::Schedule(time, &RttLogger::Attach, this);
    }
}
