#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"

#include "log/log_writer.h"
#include "log/throughput_logger.h"
#include "log/link_utilization_logger.h"

using namespace ns3;
using namespace anp;

NS_LOG_COMPONENT_DEFINE("06MultiCcas");

int main(int argc, char* argv[]) {
    uint32_t flows = 5;
    double simTime = 10.0;
    uint16_t basePort = 50000;

    std::string accessRate = "3Mbps";
    std::string accessDelay = "1ms";
    std::string coreRate = "3Mbps";
    std::string coreDelay = "20ms";

    std::string ccas[5] = {"ns3::TcpCubic", "ns3::TcpVegas", "ns3::TcpNewReno", "ns3::TcpWestwood", "ns3::TcpBbr"};

    uint32_t mtu = 1500;

    CommandLine cmd;
    cmd.AddValue("nFlows", "Number of sender/receiver pairs", flows);
    cmd.AddValue("simTime", "Simulation duration (s)", simTime);
    cmd.AddValue("bottleneckRate", "Bottleneck link rate", coreRate);
    cmd.AddValue("bottleneckDelay", "Bottleneck link delay", coreDelay);
    cmd.Parse(argc, argv);

    NodeContainer senders;
    senders.Create(flows);

    NodeContainer receivers;
    receivers.Create(flows);

    Ptr<Node> r1 = CreateObject<Node>();
    Ptr<Node> r2 = CreateObject<Node>();

    PointToPointHelper access;
    access.SetDeviceAttribute("DataRate", StringValue(accessRate));
    access.SetChannelAttribute("Delay", StringValue(accessDelay));
    access.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    PointToPointHelper core;
    core.SetDeviceAttribute("DataRate", StringValue(coreRate));    
    core.SetChannelAttribute("Delay", StringValue(coreDelay));
    core.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    std::vector<NetDeviceContainer> dev_sender_r1(flows);
    for (uint32_t i = 0; i < flows; ++i) {
        dev_sender_r1[i] = access.Install(senders.Get(i), r1);
    }

    NetDeviceContainer dev_r1_r2 = core.Install(r1, r2);

    std::vector<NetDeviceContainer> dev_r2_receiver(flows);
    for (uint32_t i = 0; i < flows; ++i) {
        dev_r2_receiver[i] = access.Install(r2, receivers.Get(i));
    }

    InternetStackHelper internet;
    internet.Install(senders);
    internet.Install(receivers);
    internet.Install(r1);
    internet.Install(r2);

    for (uint32_t i = 0; i < flows; ++i) {
        std::ostringstream path;
        path << "/NodeList/" << senders.Get(i)->GetId() << "/$ns3::TcpL4Protocol/SocketType";
        Config::Set(path.str(), TypeIdValue(TypeId::LookupByName(ccas[i])));
    }

    Ipv4AddressHelper ipv4;
    std::vector<Ipv4InterfaceContainer> if_sender_r1(flows);
    for (uint32_t i = 0; i < flows; ++i) {
        std::ostringstream subnet;
        subnet << "10.1." << (i + 1) << ".0";
        ipv4.SetBase(subnet.str().c_str(), "255.255.255.0");
        if_sender_r1[i] = ipv4.Assign(dev_sender_r1[i]);
    }

    ipv4.SetBase("10.2.0.0", "255.255.255.0");
    Ipv4InterfaceContainer if_r1_r2 = ipv4.Assign(dev_r1_r2);

    std::vector<Ipv4InterfaceContainer> if_r2_receiver(flows);
    for (uint32_t i = 0; i < flows; ++i) {
        std::ostringstream subnet;
        subnet << "10.3." << (i + 1) << ".0";
        ipv4.SetBase(subnet.str().c_str(), "255.255.255.0");
        if_r2_receiver[i] = ipv4.Assign(dev_r2_receiver[i]);
    }

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Application
    ApplicationContainer sinkApps;
    ApplicationContainer bulkApps;

    for (uint32_t i = 0; i < flows; ++i) {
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
    LogConfig cfg;
    cfg.mode = OutputMode::STDOUT;
    cfg.csv = false;
    cfg.flushEachLine = false;

    auto writer = std::make_shared<LogWriter>(cfg);

    std::vector<std::shared_ptr<anp::ThroughputLogger>> thrLoggers;
    thrLoggers.reserve(flows);
    for (uint32_t i = 0; i < flows; ++i) {
        auto sink = ns3::DynamicCast<ns3::PacketSink>(sinkApps.Get(i));

        std::ostringstream flowName;
        flowName << "flow" << i;

        auto logger = std::make_shared<anp::ThroughputLogger>(writer, ns3::MilliSeconds(1000), sink, flowName.str());
        logger->Start(ns3::Seconds(1.0));
        logger->Stop(ns3::Seconds(simTime));
        thrLoggers.push_back(logger);
    }

    double coreBps = 6e6;
    auto utilLogger = std::make_shared<LinkUtilizationLogger>(writer, ns3::MilliSeconds(1000), dev_r1_r2.Get(0), coreBps, "r1-r2");
    utilLogger->Attach();
    utilLogger->Start(ns3::Seconds(0.0));
    utilLogger->Stop(ns3::Seconds(simTime));

    Ipv4GlobalRoutingHelper g;
    Ptr<OutputStreamWrapper> routingStream = Create<OutputStreamWrapper>(&std::cout);
    g.PrintRoutingTableAllAt(Seconds(0.5), routingStream);

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();

    for (uint32_t i = 0; i < flows; ++i)
    {
    Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApps.Get(i));
    std::cout << "Flow " << i
                << " sink total bytes: " << sink->GetTotalRx()
                << std::endl;
    }

    Simulator::Destroy();
    return 0;
}