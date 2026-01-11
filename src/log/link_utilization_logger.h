#pragma once

#include "periodic_logger.h"
#include "ns3/network-module.h"

namespace anp {
    class LinkUtilizationLogger : public PeriodicLogger {
    public:
        LinkUtilizationLogger(std::shared_ptr<LogWriter> writer, ns3::Time interval, ns3::Ptr<ns3::NetDevice> deviceToWatch, double linkBps, std::string linkName);

        void Attach();

    protected:
        void DoWriteHeader() override;
        void DoSampleAndLog() override;

    private:
        void OnTx(ns3::Ptr<const ns3::Packet> p);

        ns3::Ptr<ns3::NetDevice> m_dev;
        double m_linkBps;
        std::string m_linkName;

        uint64_t m_bytesThisInterval = 0;
    };
}