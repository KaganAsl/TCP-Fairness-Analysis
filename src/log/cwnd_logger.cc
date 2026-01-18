#include "cwnd_logger.h"

#include <iomanip>
#include <sstream>

namespace anp {
    CwndLogger::CwndLogger(std::shared_ptr<LogWriter> writer, uint32_t senderNodeId, std::string flowName, bool connectAllSockets) : m_writer(std::move(writer)), m_senderNodeId(senderNodeId), m_flowName(std::move(flowName)), m_connectAllSockets(connectAllSockets) {}

    void CwndLogger::WriterHeaderOnce() {
        if (m_headerWritten) {
            return;
        }

        m_writer->WriteHeader({"time_s", "flow", "cwnd"});
        m_headerWritten = true;
    }

    void CwndLogger::OnCwndChange(uint32_t oldCwnd, uint32_t newCwnd) {
        if (newCwnd == std::numeric_limits<uint32_t>::max()) {
            return;
        }
        
        WriterHeaderOnce();

        const double t = ns3::Simulator::Now().GetSeconds();

        std::ostringstream ts, newb;
        ts << std::fixed << std::setprecision(6) << t;
        newb << newCwnd;
        m_writer->WriteRow({ts.str(), m_flowName, newb.str()});
    }

    void CwndLogger::Attach() {
        std::ostringstream path;

        if (m_connectAllSockets) {
            path << "/NodeList/" << m_senderNodeId << "/$ns3::TcpL4Protocol/SocketList/*/CongestionWindow";
        } else {
            path << "/NodeList/" << m_senderNodeId << "/$ns3::TcpL4Protocol/SocketList/0/CongestionWindow";
        }

        ns3::Config::ConnectWithoutContext(path.str(), ns3::MakeCallback(&CwndLogger::OnCwndChange, this));
    }

    void CwndLogger::AttachAt(ns3::Time time) {
        ns3::Simulator::Schedule(time, &CwndLogger::Attach, this);
    }
}