#include "retx_logger.h"

#include <iomanip>
#include <sstream>

namespace anp {
    RetxLogger::RetxLogger(std::shared_ptr<LogWriter> writer, uint32_t senderNodeId, std::string flowName, bool connectAllSockets) 
        : m_writer(std::move(writer)), m_senderNodeId(senderNodeId), m_flowName(std::move(flowName)), m_connectAllSockets(connectAllSockets) {}

    void RetxLogger::WriteHeaderOnce() {
        if (m_headerWritten) {
            return;
        }

        m_writer->WriteHeader({"time_s", "flow", "seq", "retx_count"});
        m_headerWritten = true;
    }

    void RetxLogger::OnTx(ns3::Ptr<const ns3::Packet> packet, const ns3::TcpHeader& header, ns3::Ptr<const ns3::TcpSocketBase> socket) {
        uint32_t seq = header.GetSequenceNumber().GetValue();
        
        if (m_highestSeq > 0 && seq < m_highestSeq) {
            ++m_retxCount;
            WriteHeaderOnce();

            const double t = ns3::Simulator::Now().GetSeconds();

            std::ostringstream ts, seqStr, countStr;
            ts << std::fixed << std::setprecision(6) << t;
            seqStr << seq;
            countStr << m_retxCount;
            m_writer->WriteRow({ts.str(), m_flowName, seqStr.str(), countStr.str()});
        }
        
        if (seq > m_highestSeq) {
            m_highestSeq = seq;
        }
    }

    void RetxLogger::Attach() {
        std::ostringstream path;

        if (m_connectAllSockets) {
            path << "/NodeList/" << m_senderNodeId << "/$ns3::TcpL4Protocol/SocketList/*/Tx";
        } else {
            path << "/NodeList/" << m_senderNodeId << "/$ns3::TcpL4Protocol/SocketList/0/Tx";
        }

        ns3::Config::ConnectWithoutContext(path.str(), ns3::MakeCallback(&RetxLogger::OnTx, this));
    }

    void RetxLogger::AttachAt(ns3::Time time) {
        ns3::Simulator::Schedule(time, &RetxLogger::Attach, this);
    }
}
