#include "drop_logger.h"

#include <iomanip>
#include <sstream>

namespace anp {
    DropLogger::DropLogger(std::shared_ptr<LogWriter> writer, ns3::Ptr<ns3::QueueDisc> queueDisc, std::string name) 
        : m_writer(std::move(writer)), m_queueDisc(queueDisc), m_name(std::move(name)) {}

    void DropLogger::WriteHeaderOnce() {
        if (m_headerWritten) {
            return;
        }

        m_writer->WriteHeader({"time_s", "queue", "pkt_size", "drop_count", "drop_bytes"});
        m_headerWritten = true;
    }

    void DropLogger::OnDrop(ns3::Ptr<const ns3::QueueDiscItem> item) {
        ++m_dropCount;
        m_dropBytes += item->GetSize();
        
        WriteHeaderOnce();

        const double t = ns3::Simulator::Now().GetSeconds();

        std::ostringstream ts, sizeStr, countStr, bytesStr;
        ts << std::fixed << std::setprecision(6) << t;
        sizeStr << item->GetSize();
        countStr << m_dropCount;
        bytesStr << m_dropBytes;
        m_writer->WriteRow({ts.str(), m_name, sizeStr.str(), countStr.str(), bytesStr.str()});
    }

    void DropLogger::Attach() {
        m_queueDisc->TraceConnectWithoutContext("Drop", ns3::MakeCallback(&DropLogger::OnDrop, this));
    }
}
