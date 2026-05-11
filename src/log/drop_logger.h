#pragma once

#include "log_writer.h"
#include "ns3/core-module.h"
#include "ns3/traffic-control-module.h"

#include <memory>
#include <string>

namespace anp {
    class DropLogger {
    public:
        DropLogger(std::shared_ptr<LogWriter> writer, ns3::Ptr<ns3::QueueDisc> queueDisc, std::string name = "bottleneck");
        void Attach();
        uint64_t GetDropCount() const { return m_dropCount; }
        uint64_t GetDropBytes() const { return m_dropBytes; }
        
    private:
        void WriteHeaderOnce();
        void OnDrop(ns3::Ptr<const ns3::QueueDiscItem> item);

        std::shared_ptr<LogWriter> m_writer;
        ns3::Ptr<ns3::QueueDisc> m_queueDisc;
        std::string m_name;
        bool m_headerWritten = false;
        uint64_t m_dropCount = 0;
        uint64_t m_dropBytes = 0;
    };
}
