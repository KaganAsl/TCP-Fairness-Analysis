#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/traffic-control-module.h"

#include "log/log_writer.h"
#include "log/throughput_logger.h"
#include "log/cwnd_logger.h"
#include "log/rtt_logger.h"
#include "log/retx_logger.h"
#include "log/drop_logger.h"

using namespace ns3;
using namespace anp;

NS_LOG_COMPONENT_DEFINE("SymmetricRttSimulation");

static uint64_t ComputeBdp(const DataRate& bottleneckRate, const Time& rtt) {
    long double bits = (long double)bottleneckRate.GetBitRate() * (long double)rtt.GetSeconds();
    long double bytes = bits / 8.0L;
    if (bytes < 1.0L) {
        return 1;
    }
    return (uint64_t)(bytes + 0.5L);
}

int main(int argc, char* argv[]) {
    uint32_t flowPerCca = 1;
    double simTime = 10.0;
    uint16_t basePort = 50000;
    uint32_t mtu = 1500;
    double bdpFactor = 1.0;
    bool enableEcn = true;

    std::string accessRateStr = "10Mbps";
    std::string accessDelayStr = "1ms";
    std::string coreRateStr = "50Mbps";
    std::string coreDelayStr = "20ms";

    std::string queueDisc = "FifoQueueDisc";

    std::string csvFileName = "result";
    std::string folderPath = "contrib/advanced_network_paper/result/ecn/";

    std::string ccas[] = {"TcpBbr", "TcpNewReno", "TcpWestwood", "TcpVegas", "TcpCubic"};
    uint32_t flows = std::size(ccas);

    CommandLine cmd;
    cmd.AddValue("sim-time", "Simulation duration (s)", simTime);
    cmd.AddValue("flow-per-cca", "Flows per congestion control algorithm", flowPerCca);
    cmd.AddValue("mtu", "Maximum Transmission Unit (byte)", mtu);
    cmd.AddValue("bdp", "Bandwidth delay product factor", bdpFactor);
    cmd.AddValue("access-rate", "Access link rate (ex: \"10Mbps\")", accessRateStr);
    cmd.AddValue("access-delay", "Access delay (ex: \"10ms\")", accessDelayStr);
    cmd.AddValue("core-rate", "Core link rate (ex: \"1Gbps\")", coreRateStr);
    cmd.AddValue("core-delay", "Core delay (ex: \"1s\")", coreDelayStr);
    cmd.AddValue("queue-disc", "Queue discipline (FifoQueueDisc, PieQueueDisc, FqCoDelQueueDisc)", queueDisc);
    cmd.AddValue("ecn", "Enable ECN (true/false)", enableEcn);
    cmd.AddValue("file-name", "Result file name", csvFileName);
    cmd.Parse(argc, argv);

    // Enable ECN on TCP sockets
    if (enableEcn) {
        Config::SetDefault("ns3::TcpSocketBase::UseEcn", StringValue("On"));
    }

    uint32_t totalFlows = flows * flowPerCca;

    // Node
    NodeContainer senders;
    senders.Create(totalFlows);
    NodeContainer receivers;
    receivers.Create(totalFlows);
    Ptr<Node> r1 = CreateObject<Node>();
    Ptr<Node> r2 = CreateObject<Node>();

    // Attribute
    PointToPointHelper access;
    access.SetDeviceAttribute("DataRate", StringValue(accessRateStr));
    access.SetChannelAttribute("Delay", StringValue(accessDelayStr));
    access.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    PointToPointHelper core;
    core.SetDeviceAttribute("DataRate", StringValue(coreRateStr));    
    core.SetChannelAttribute("Delay", StringValue(coreDelayStr));
    core.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    // Dev
    std::vector<NetDeviceContainer> dev_sender_r1(totalFlows);
    for (uint32_t i = 0; i < totalFlows; ++i) {
        dev_sender_r1[i] = access.Install(senders.Get(i), r1);
    }

    NetDeviceContainer dev_r1_r2 = core.Install(r1, r2);

    std::vector<NetDeviceContainer> dev_r2_receiver(totalFlows);
    for (uint32_t i = 0; i < totalFlows; ++i) {
        dev_r2_receiver[i] = access.Install(r2, receivers.Get(i));
    }

    // Internet
    InternetStackHelper internet;
    internet.Install(senders);
    internet.Install(receivers);
    internet.Install(r1);
    internet.Install(r2);

    DataRate coreRate(coreRateStr);
    Time accessDelay(accessDelayStr);
    Time coreDelay(coreDelayStr);
    Time rtt = 2 * (2 * accessDelay + coreDelay);

    double bdpBytes = ComputeBdp(coreRate, rtt) * bdpFactor;

    TrafficControlHelper tch;
    if (queueDisc.find("FqCoDel") != std::string::npos) {
        if (enableEcn) {
            tch.SetRootQueueDisc("ns3::" + queueDisc, "UseEcn", BooleanValue(true));
        } else {
            tch.SetRootQueueDisc("ns3::" + queueDisc);
        }
    } else if (queueDisc.find("Pie") != std::string::npos) {
        if (enableEcn) {
            tch.SetRootQueueDisc("ns3::" + queueDisc, "MaxSize", QueueSizeValue(QueueSize(QueueSizeUnit::BYTES, bdpBytes)), "UseEcn", BooleanValue(true));
        } else {
            tch.SetRootQueueDisc("ns3::" + queueDisc, "MaxSize", QueueSizeValue(QueueSize(QueueSizeUnit::BYTES, bdpBytes)));
        }
    } else {
        tch.SetRootQueueDisc("ns3::" + queueDisc, "MaxSize", QueueSizeValue(QueueSize(QueueSizeUnit::BYTES, bdpBytes)));
        if (enableEcn) {
            std::cout << "Warning: " << queueDisc << " does not support ECN marking.\n";
        }
    }
    QueueDiscContainer qdiscs = tch.Install(dev_r1_r2);

    for (uint32_t i = 0; i < totalFlows; i = i + flowPerCca) {
        for (uint32_t j = 0; j < flowPerCca; ++j) {
            std::ostringstream path;
            path << "/NodeList/" << senders.Get(i + j)->GetId() << "/$ns3::TcpL4Protocol/SocketType";
            Config::Set(path.str(), TypeIdValue(TypeId::LookupByName("ns3::" + ccas[i / flowPerCca])));
        }
    }

    // Ip
    Ipv4AddressHelper ipv4;
    std::vector<Ipv4InterfaceContainer> if_sender_r1(totalFlows);
    for (uint32_t i = 0; i < totalFlows; ++i) {
        std::ostringstream subnet;
        subnet << "10.1." << (i + 1) << ".0";
        ipv4.SetBase(subnet.str().c_str(), "255.255.255.0");
        if_sender_r1[i] = ipv4.Assign(dev_sender_r1[i]);
    }

    ipv4.SetBase("10.2.0.0", "255.255.255.0");
    Ipv4InterfaceContainer if_r1_r2 = ipv4.Assign(dev_r1_r2);

    std::vector<Ipv4InterfaceContainer> if_r2_receiver(totalFlows);
    for (uint32_t i = 0; i < totalFlows; ++i) {
        std::ostringstream subnet;
        subnet << "10.3." << (i + 1) << ".0";
        ipv4.SetBase(subnet.str().c_str(), "255.255.255.0");
        if_r2_receiver[i] = ipv4.Assign(dev_r2_receiver[i]);
    }

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Application
    ApplicationContainer sinkApps;
    ApplicationContainer bulkApps;

    for (uint32_t i = 0; i < totalFlows; ++i) {
        uint16_t port = basePort + i;

        // Receiver
        Address sinkAddr(InetSocketAddress(if_r2_receiver[i].GetAddress(1), port));
        PacketSinkHelper sinkHelper("ns3::TcpSocketFactory", sinkAddr);
        sinkApps.Add(sinkHelper.Install(receivers.Get(i)));

        // Sender
        BulkSendHelper bulkHelper("ns3::TcpSocketFactory", sinkAddr);
        bulkHelper.SetAttribute("MaxBytes", UintegerValue(0));
        bulkApps.Add(bulkHelper.Install(senders.Get(i)));
    }

    sinkApps.Start(Seconds(0.0));
    sinkApps.Stop(Seconds(simTime));
    
    bulkApps.Start(Seconds(1.0));
    bulkApps.Stop(Seconds(simTime));

    // Logging
    LogConfig cfgThroughput;
    cfgThroughput.mode = OutputMode::FILE;
    cfgThroughput.filePath = folderPath + csvFileName + "_throughput.csv";
    cfgThroughput.csv = true;
    cfgThroughput.flushEachLine = false;

    auto writerThroughput = std::make_shared<LogWriter>(cfgThroughput);
    std::vector<std::shared_ptr<anp::ThroughputLogger>> thrLoggers;
    thrLoggers.reserve(totalFlows);
    for (uint32_t i = 0; i < totalFlows; i = i + flowPerCca) {
        for (uint32_t j = 0; j < flowPerCca; ++j) {
            auto sink = ns3::DynamicCast<ns3::PacketSink>(sinkApps.Get(i + j));
            std::ostringstream flowName;
            flowName << ccas[i / flowPerCca] << "_" << i + j;
            auto logger = std::make_shared<anp::ThroughputLogger>(writerThroughput, ns3::MilliSeconds(100), sink, flowName.str());
            logger->Start(ns3::Seconds(1.0));
            logger->Stop(ns3::Seconds(simTime));
            thrLoggers.push_back(logger);
        }
    }

    LogConfig cfgCwnd;
    cfgCwnd.mode = OutputMode::FILE;
    cfgCwnd.filePath = folderPath + csvFileName + "_cwnd.csv";
    cfgCwnd.csv = true;
    cfgCwnd.flushEachLine = false;

    auto writerCwnd = std::make_shared<LogWriter>(cfgCwnd);
    std::vector<std::shared_ptr<anp::CwndLogger>> cwndLoggers;
    cwndLoggers.reserve(totalFlows);
    for (uint32_t i = 0; i < totalFlows; i = i + flowPerCca) {
        for (uint32_t j = 0; j < flowPerCca; ++j) {
            uint32_t senderId = senders.Get(i + j)->GetId();
            std::ostringstream flowName;
            flowName << ccas[i / flowPerCca] << "_" << i + j;
            auto cwndLogger = std::make_shared<anp::CwndLogger>(writerCwnd, senderId, flowName.str(), true);
            cwndLogger->AttachAt(ns3::Seconds(1.01));
            cwndLoggers.push_back(cwndLogger);
        }
    }

    LogConfig cfgRtt;
    cfgRtt.mode = OutputMode::FILE;
    cfgRtt.filePath = folderPath + csvFileName + "_rtt.csv";
    cfgRtt.csv = true;
    cfgRtt.flushEachLine = false;

    auto writerRtt = std::make_shared<LogWriter>(cfgRtt);
    std::vector<std::shared_ptr<anp::RttLogger>> rttLoggers;
    rttLoggers.reserve(totalFlows);
    for (uint32_t i = 0; i < totalFlows; i = i + flowPerCca) {
        for (uint32_t j = 0; j < flowPerCca; ++j) {
            uint32_t senderId = senders.Get(i + j)->GetId();
            std::ostringstream flowName;
            flowName << ccas[i / flowPerCca] << "_" << i + j;
            auto rttLogger = std::make_shared<anp::RttLogger>(writerRtt, senderId, flowName.str(), true);
            rttLogger->AttachAt(ns3::Seconds(1.01));
            rttLoggers.push_back(rttLogger);
        }
    }

    LogConfig cfgRetx;
    cfgRetx.mode = OutputMode::FILE;
    cfgRetx.filePath = folderPath + csvFileName + "_retx.csv";
    cfgRetx.csv = true;
    cfgRetx.flushEachLine = false;

    auto writerRetx = std::make_shared<LogWriter>(cfgRetx);
    std::vector<std::shared_ptr<anp::RetxLogger>> retxLoggers;
    retxLoggers.reserve(totalFlows);
    for (uint32_t i = 0; i < totalFlows; i = i + flowPerCca) {
        for (uint32_t j = 0; j < flowPerCca; ++j) {
            uint32_t senderId = senders.Get(i + j)->GetId();
            std::ostringstream flowName;
            flowName << ccas[i / flowPerCca] << "_" << i + j;
            auto retxLogger = std::make_shared<anp::RetxLogger>(writerRetx, senderId, flowName.str(), true);
            retxLogger->AttachAt(ns3::Seconds(1.01));
            retxLoggers.push_back(retxLogger);
        }
    }

    LogConfig cfgDrop;
    cfgDrop.mode = OutputMode::FILE;
    cfgDrop.filePath = folderPath + csvFileName + "_drop.csv";
    cfgDrop.csv = true;
    cfgDrop.flushEachLine = false;

    auto writerDrop = std::make_shared<LogWriter>(cfgDrop);
    auto dropLogger = std::make_shared<anp::DropLogger>(writerDrop, qdiscs.Get(0), "r1_to_r2");
    dropLogger->Attach();

    // Simulation
    std::cout << "Simulation is starting: " << "Simulation time=" << simTime << " Flow per cca=" << flowPerCca << " Mtu=" << mtu << " Bdp=" << bdpFactor << " Access-rate=" << accessRateStr << " Access-delay=" << accessDelayStr << " Core-rate=" << coreRateStr << " Core-delay=" << coreDelayStr << " Queue=" << queueDisc << " ECN=" << (enableEcn ? "on" : "off") << ".\n";
    Simulator::Stop(Seconds(simTime));
    Simulator::Run();
    Simulator::Destroy();
    /*
    for (uint32_t i = 0; i < totalFlows; ++i) {
        for (uint32_t j = 0; j < flowPerCca; j++) {
            Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApps.Get(i + j));
            std::cout << ccas[i / flowPerCca] << i + j
                        << " sink total bytes: " << sink->GetTotalRx()
                        << std::endl;
        }
    }
    */
    std::cout << "Simulation end.\n";

    return 0;
}
