#pragma once

#include "ns3/core-module.h"
#include "log_writer.h"

#include <memory>

namespace anp {
    class PeriodicLogger {
    public:
        PeriodicLogger(std::shared_ptr<LogWriter> writer, ns3::Time interval) : m_writer(std::move(writer)), m_interval(interval) {}

        virtual ~PeriodicLogger() = default;

        void Start(ns3::Time startTime) {
            m_running = true;
            ns3::Simulator::Schedule(startTime, &PeriodicLogger::Tick, this);
        }

        void Stop(ns3::Time stopTime) {
            ns3::Simulator::Schedule(stopTime, &PeriodicLogger::StopNow, this);
        }

    protected:
        virtual void DoWriteHeader() = 0;
        virtual void DoSampleAndLog() = 0;

        std::shared_ptr<LogWriter> m_writer;
        ns3::Time m_interval;
        
    private:
        void StopNow() {
            m_running = false;
        }

        void Tick() {
            if (!m_running) {
                return;
            }
            if (!m_headerWritten) {
                DoWriteHeader();
                m_headerWritten = true;
            }
            DoSampleAndLog();
            ns3::Simulator::Schedule(m_interval, &PeriodicLogger::Tick, this);
        }
        bool m_running = false;
        bool m_headerWritten = false;
    };
}