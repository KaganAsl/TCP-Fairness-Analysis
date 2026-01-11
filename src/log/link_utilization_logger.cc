#include "link_utilization_logger.h"

#include "ns3/point-to-point-net-device.h"
#include <iomanip>
#include <sstream>

namespace anp {
    LinkUtilizationLogger::LinkUtilizationLogger(std::shared_ptr<LogWriter> writer, ns3::Time interval, ns3::Ptr<ns3::NetDevice> deviceToWatch, double linkBps, std::string linkName) : PeriodicLogger(std::move(writer), interval), m_dev(deviceToWatch), m_linkBps(linkBps), m_linkName(std::move(linkName)) {}

    void LinkUtilizationLogger::Attach() {
        m_dev->TraceConnectWithoutContext("PhyTxEnd", ns3::MakeCallback(&LinkUtilizationLogger::OnTx, this));
    }

    void LinkUtilizationLogger::OnTx(ns3::Ptr<const ns3::Packet> p) {
        m_bytesThisInterval += p->GetSize();
    }

    void LinkUtilizationLogger::DoWriteHeader() {
        m_writer->WriteHeader({"time_s", "link", "tx_bytes_interval", "utilization"});
    }

    void LinkUtilizationLogger::DoSampleAndLog() {
        double t = ns3::Simulator::Now().GetSeconds();
        uint64_t bytes = m_bytesThisInterval;
        m_bytesThisInterval = 0;

        double bits = bytes * 8.0;
        double util = 0.0;
        double denom = m_linkBps * m_interval.GetSeconds();

        if (denom > 0.0) {
            util = bits / denom;
        }

        std::ostringstream ts, b, u;
        ts << std::fixed << std::setprecision(6) << t;
        b << bytes;
        u << std::fixed << std::setprecision(6) << util;

        m_writer->WriteRow({ts.str(), m_linkName, b.str(), u.str()});
    }
}