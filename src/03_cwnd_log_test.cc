#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"

#include "log/cwnd_logger.h"

using namespace ns3;
using namespace anp;

NS_LOG_COMPONENT_DEFINE("Step1SimpleSendReceive");

int main(int argc, char* argv[]) {
    std::string accessRate = "10Mbps";
    std::string accessDelay = "10ms";
    std::string coreRate = "5Mbps";
    std::string coreDelay = "10ms";
    uint32_t mtu = 1500;

    double simTime = 5.0;
    uint16_t port = 50000;

    CommandLine cmd;
    cmd.AddValue("simTime", "Simulation time (s)", simTime);
    cmd.AddValue("coreRate", "Router-to-router link data rate", coreRate);
    cmd.AddValue("coreDelay", "Router-to-router link delay", coreDelay);
    cmd.Parse(argc, argv);

    NodeContainer nodes;
    nodes.Create(4);

    Ptr<Node> sender = nodes.Get(0);
    Ptr<Node> r1 = nodes.Get(1);
    Ptr<Node> r2 = nodes.Get(2);
    Ptr<Node> receiver = nodes.Get(3);

    PointToPointHelper access;
    access.SetDeviceAttribute("DataRate", StringValue(accessRate));
    access.SetChannelAttribute("Delay", StringValue(accessDelay));
    access.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    PointToPointHelper core;
    core.SetDeviceAttribute("DataRate", StringValue(coreRate));
    core.SetChannelAttribute("Delay", StringValue(coreDelay));
    core.SetDeviceAttribute("Mtu", UintegerValue(mtu));
    core.SetQueue("ns3::DropTailQueue", "MaxSize", StringValue("5p"));

    NetDeviceContainer dev_sender_r1 = access.Install(sender, r1);
    NetDeviceContainer dev_r1_r2 = core.Install(r1, r2);
    NetDeviceContainer dev_r2_receiver = access.Install(r2, receiver);

    InternetStackHelper internet;
    internet.Install(nodes);

    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.0.1.0", "255.255.255.0");
    Ipv4InterfaceContainer if_sender_r1 = ipv4.Assign(dev_sender_r1);
    ipv4.SetBase("10.0.2.0", "255.255.255.0");
    Ipv4InterfaceContainer if_r1_r2 = ipv4.Assign(dev_r1_r2);
    ipv4.SetBase("10.0.3.0", "255.255.255.0");
    Ipv4InterfaceContainer if_r2_receiver = ipv4.Assign(dev_r2_receiver);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Application
    // Sink
    Address sinkAddr(InetSocketAddress(if_r2_receiver.GetAddress(1), port));
    PacketSinkHelper sinkHelper("ns3::TcpSocketFactory", sinkAddr);
    ApplicationContainer sinkApps = sinkHelper.Install(receiver);
    sinkApps.Start(Seconds(0.0));
    sinkApps.Stop(Seconds(simTime));

    // Bulk
    BulkSendHelper senderBulk("ns3::TcpSocketFactory", sinkAddr);
    senderBulk.SetAttribute("MaxBytes", UintegerValue(0));
    ApplicationContainer senderApps = senderBulk.Install(sender);
    senderApps.Start(Seconds(1.0));
    senderApps.Stop(Seconds(simTime));

    // Logging
    LogConfig cfg;
    cfg.mode = OutputMode::STDOUT;
    cfg.csv = false;
    cfg.flushEachLine = false;

    auto writer = std::make_shared<LogWriter>(cfg);
    uint32_t senderId = sender->GetId();
    auto cwndLogger = std::make_shared<anp::CwndLogger>(writer, senderId, "flow0", true);
    cwndLogger->AttachAt(ns3::Seconds(1.1));

    Ipv4GlobalRoutingHelper g;
    Ptr<OutputStreamWrapper> routingStream = Create<OutputStreamWrapper>(&std::cout);
    g.PrintRoutingTableAllAt(Seconds(0.5), routingStream);

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();

    Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApps.Get(0));
    std::cout << "Total bytes received by sink: " << sink->GetTotalRx() << std::endl;

    Simulator::Destroy();
    return 0;
}