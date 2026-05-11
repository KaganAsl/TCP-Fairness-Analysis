#pragma once

#include "log_writer.h"
#include "ns3/core-module.h"
#include "ns3/tcp-header.h"
#include "ns3/tcp-socket-base.h"

#include <memory>
#include <string>

namespace anp {
    class RetxLogger {
    public:
        RetxLogger(std::shared_ptr<LogWriter> writer, uint32_t senderNodeId, std::string flowName = "flow0", bool connectAllSockets = true);
        void Attach();
        void AttachAt(ns3::Time time);
        uint64_t GetRetxCount() const { return m_retxCount; }
        
    private:
        void WriteHeaderOnce();
        void OnTx(ns3::Ptr<const ns3::Packet> packet, const ns3::TcpHeader& header, ns3::Ptr<const ns3::TcpSocketBase> socket);

        std::shared_ptr<LogWriter> m_writer;
        uint32_t m_senderNodeId;
        std::string m_flowName;
        bool m_connectAllSockets;
        bool m_headerWritten = false;
        uint64_t m_retxCount = 0;
        uint32_t m_highestSeq = 0;
    };
}
