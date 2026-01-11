#pragma once

#include "ns3/applications-module.h"
#include "periodic_logger.h"

namespace anp {
    class ThroughputLogger : public PeriodicLogger {
    public:
        ThroughputLogger(std::shared_ptr<LogWriter> writer, ns3::Time interval, ns3::Ptr<ns3::PacketSink> sink, std::string flowName) : PeriodicLogger(std::move(writer), interval), m_sink(sink), m_flowName(std::move(flowName)) {}

    protected:
        void DoWriteHeader() override;
        void DoSampleAndLog() override;

    private:
        ns3::Ptr<ns3::PacketSink> m_sink;
        std::string m_flowName;
        uint64_t m_lastRxBytes = 0;
    };
}