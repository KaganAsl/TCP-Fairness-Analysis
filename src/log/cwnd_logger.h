#pragma once

#include "log_writer.h"
#include "ns3/core-module.h"

#include <memory>
#include <string>

namespace anp {
    class CwndLogger {
    public:
        CwndLogger(std::shared_ptr<LogWriter> writer, uint32_t senderNodeId, std::string flowName = "flow0", bool connectAllSockets = true);
        void Attach();
        void AttachAt(ns3::Time time);
        
    private:
        void WriterHeaderOnce();
        void OnCwndChange(uint32_t oldCwnd, uint32_t newCwnd);

        std::shared_ptr<LogWriter> m_writer;
        uint32_t m_senderNodeId;
        std::string m_flowName;
        bool m_connectAllSockets;
        bool m_headerWritten = false;
    };
}