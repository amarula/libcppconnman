#include <gtest/gtest.h>

#include <amarula/dbus/connman/gconnman.hpp>
#include <amarula/dbus/connman/gservice.hpp>
#include <amarula/dbus/connman/gtechnology.hpp>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "thread_bundle.hpp"

using Amarula::DBus::G::Connman::Connman;

using Error = Amarula::DBus::G::Connman::ServProperties::Error;
using State = Amarula::DBus::G::Connman::ServProperties::State;
using Type = Amarula::DBus::G::Connman::TechProperties::Type;
using ServType = Amarula::DBus::G::Connman::ServProperties::Type;
using IPv4 = Amarula::DBus::G::Connman::IPv4;
using IPv6 = Amarula::DBus::G::Connman::IPv6;
using Proxy = Amarula::DBus::G::Connman::Proxy;

TEST(Connman, getServs) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();
        manager->onTechnologiesChanged([main_tid = thread_bundle.main_tid,
                                        loop_tid = thread_bundle.loop_tid](
                                           const auto& technologies) {
            const auto callback_tid = std::this_thread::get_id();
            EXPECT_NE(callback_tid, main_tid);
            EXPECT_NE(callback_tid, loop_tid);
            ASSERT_FALSE(technologies.empty()) << "No technologies returned";

            // Power on all technologies
            for (const auto& tech : technologies) {
                tech->onPropertyChanged([main_tid, loop_tid](const auto& prop) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                    EXPECT_TRUE(prop.isPowered())
                        << "Technology " << prop.getName()
                        << " was not powered ON";
                    std::cout << "onPropertyChanged:\n";
                    std::cout << prop;
                });
                const auto prop = tech->properties();
                const auto name = prop.getName();
                if (!prop.isPowered()) {
                    tech->setPowered(true, [main_tid, loop_tid,
                                            name](auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success)
                            << "Set power for " << name << " did not succeed";
                    });
                }
            }
        });

        manager->onServicesChanged(
            [&called, main_tid = thread_bundle.main_tid,
             loop_tid = thread_bundle.loop_tid](const auto& services) {
                called = true;
                const auto callback_tid = std::this_thread::get_id();
                EXPECT_NE(callback_tid, main_tid);
                EXPECT_NE(callback_tid, loop_tid);
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    std::cout << props;
                }
            });
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setNameServers) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    const std::vector<std::string> name_servers{"8.8.8.8",
                                                                "4.4.4.4"};
                    serv->setNameServers(name_servers, [serv, name,
                                                        name_servers, main_tid,
                                                        loop_tid](
                                                           auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success) << "Set setNameServers for "
                                             << name << " did not succeed";
                        EXPECT_EQ(
                            serv->properties().getNameserversConfiguration(),
                            name_servers);
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setTimeServers) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    const std::vector<std::string> time_servers{
                        "pool.ntp.org", "time.google.com"};
                    serv->setTimeServers(time_servers, [serv, name,
                                                        time_servers, main_tid,
                                                        loop_tid](
                                                           auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success) << "Set setTimeServers for "
                                             << name << " did not succeed";
                        EXPECT_EQ(
                            serv->properties().getTimeserversConfiguration(),
                            time_servers);
                        serv->setTimeServers({}, [serv, name, main_tid,
                                                  loop_tid](auto success) {
                            const auto callback_tid =
                                std::this_thread::get_id();
                            EXPECT_NE(callback_tid, main_tid);
                            EXPECT_NE(callback_tid, loop_tid);
                            EXPECT_TRUE(success) << "Reset setTimeServers for "
                                                 << name << " did not succeed";
                            EXPECT_FALSE(serv->properties()
                                             .getTimeserversConfiguration()
                                             .has_value());
                        });
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setDomains) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    const std::vector<std::string> domains{"example.com",
                                                           "example.org"};
                    serv->setDomains(domains, [serv, name, domains, main_tid,
                                               loop_tid](auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success) << "Set setDomains for " << name
                                             << " did not succeed";
                        EXPECT_EQ(serv->properties().getDomainsConfiguration(),
                                  domains);
                        serv->setDomains({}, [serv, name, main_tid,
                                              loop_tid](auto success) {
                            const auto callback_tid =
                                std::this_thread::get_id();
                            EXPECT_NE(callback_tid, main_tid);
                            EXPECT_NE(callback_tid, loop_tid);
                            EXPECT_TRUE(success) << "Reset setDomains for "
                                                 << name << " did not succeed";
                            EXPECT_FALSE(serv->properties()
                                             .getDomainsConfiguration()
                                             .has_value());
                        });
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setIPv4Configuration) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    const auto ipv4_config =
                        IPv4(IPv4::Method::Manual, "192.168.1.100",
                             "255.255.255.0", "192.168.1.1");
                    serv->setIPv4(ipv4_config, [serv, name, main_tid,
                                                loop_tid](auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success)
                            << "Set setIPv4Configuration manual for " << name
                            << " did not succeed";
                        const auto ipv4_config = IPv4(IPv4::Method::Dhcp);
                        serv->setIPv4(ipv4_config, [name, main_tid,
                                                    loop_tid](auto success) {
                            const auto callback_tid =
                                std::this_thread::get_id();
                            EXPECT_NE(callback_tid, main_tid);
                            EXPECT_NE(callback_tid, loop_tid);
                            EXPECT_TRUE(success)
                                << "Set setIPv4Configuration dhcp for " << name
                                << " did not succeed";
                        });
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setIPv6Configuration) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    const auto ipv6_config =
                        IPv6(IPv6::Method::Manual, "2001:db8::100", 64,
                             "2001:db8::1", IPv6::Privacy::Preferred);
                    serv->setIPv6(ipv6_config, [serv, name, main_tid,
                                                loop_tid](auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success)
                            << "Set setIPv6Configuration manual for " << name
                            << " did not succeed";
                        const auto ipv6_config = IPv6(IPv6::Method::Auto);
                        serv->setIPv6(ipv6_config, [name, main_tid,
                                                    loop_tid](auto success) {
                            const auto callback_tid =
                                std::this_thread::get_id();
                            EXPECT_NE(callback_tid, main_tid);
                            EXPECT_NE(callback_tid, loop_tid);
                            EXPECT_TRUE(success)
                                << "Set setIPv6Configuration auto for " << name
                                << " did not succeed";
                        });
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setProxyConfiguration) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    const auto proxy_config =
                        Proxy(Proxy::Method::Manual, "",
                              {"proxy.example.com:8080"}, {"localhost"});
                    serv->setProxy(proxy_config, [serv, name, proxy_config,
                                                  main_tid,
                                                  loop_tid](auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success)
                            << "Set setProxyConfiguration manual for " << name
                            << " did not succeed";
                        const auto manual =
                            serv->properties().getProxyConfiguration();
                        EXPECT_TRUE(manual.has_value());
                        if (manual) {
                            EXPECT_EQ(manual->getMethod(),
                                      Proxy::Method::Manual);
                            EXPECT_EQ(manual->getServers(),
                                      proxy_config.getServers());
                            EXPECT_EQ(manual->getExcludes(),
                                      proxy_config.getExcludes());
                        }
                        const std::string pac_url =
                            "http://proxy.example.com/proxy.pac";
                        serv->setProxy(
                            Proxy(Proxy::Method::Auto, pac_url),
                            [serv, name, pac_url, main_tid,
                             loop_tid](auto success) {
                                const auto callback_tid =
                                    std::this_thread::get_id();
                                EXPECT_NE(callback_tid, main_tid);
                                EXPECT_NE(callback_tid, loop_tid);
                                EXPECT_TRUE(success)
                                    << "Set setProxyConfiguration auto for "
                                    << name << " did not succeed";
                                const auto automatic =
                                    serv->properties().getProxyConfiguration();
                                EXPECT_TRUE(automatic.has_value());
                                if (automatic) {
                                    EXPECT_EQ(automatic->getMethod(),
                                              Proxy::Method::Auto);
                                    // connman does not store the URL of a
                                    // hidden service, which has no name.
                                    if (!name.empty()) {
                                        EXPECT_EQ(automatic->getUrl(), pac_url);
                                    }
                                }
                                serv->setProxy(
                                    Proxy(Proxy::Method::Direct),
                                    [serv, name, main_tid,
                                     loop_tid](auto success) {
                                        const auto callback_tid =
                                            std::this_thread::get_id();
                                        EXPECT_NE(callback_tid, main_tid);
                                        EXPECT_NE(callback_tid, loop_tid);
                                        EXPECT_TRUE(success)
                                            << "Set setProxyConfiguration "
                                               "direct for "
                                            << name << " did not succeed";
                                        const auto direct =
                                            serv->properties()
                                                .getProxyConfiguration();
                                        EXPECT_TRUE(direct.has_value());
                                        if (direct) {
                                            EXPECT_EQ(direct->getMethod(),
                                                      Proxy::Method::Direct);
                                        }
                                    });
                            });
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, setMDNS) {
    bool called = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        auto do_on_servs = [&called, main_tid = thread_bundle.main_tid,
                            loop_tid = thread_bundle.loop_tid](
                               const auto& services,
                               const bool check_thread_id = true) {
            if (!called) {
                called = true;
                if (check_thread_id) {
                    const auto callback_tid = std::this_thread::get_id();
                    EXPECT_NE(callback_tid, main_tid);
                    EXPECT_NE(callback_tid, loop_tid);
                }
                ASSERT_FALSE(services.empty());
                for (const auto& serv : services) {
                    const auto props = serv->properties();
                    const auto name = props.getName();
                    std::cout << props;
                    serv->onPropertyChanged([](const auto& properties) {
                        std::cout << "onPropertyChange:\n";
                        std::cout << properties;
                    });
                    serv->setMDNS(true, [serv, name, main_tid,
                                         loop_tid](auto success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success) << "Set setMDNS true for " << name
                                             << " did not succeed";
                        EXPECT_TRUE(
                            serv->properties().isMDNSConfigurationEnabled());
                        serv->setMDNS(false, [serv, name, main_tid,
                                              loop_tid](auto success) {
                            const auto callback_tid =
                                std::this_thread::get_id();
                            EXPECT_NE(callback_tid, main_tid);
                            EXPECT_NE(callback_tid, loop_tid);
                            EXPECT_TRUE(success) << "Set setMDNS false for "
                                                 << name << " did not succeed";
                            EXPECT_FALSE(serv->properties()
                                             .isMDNSConfigurationEnabled());
                        });
                    });
                }
            }
        };

        if (manager->services().empty()) {
            manager->onServicesChanged(do_on_servs);
        } else {
            do_on_servs(manager->services(), false);
        }
    }
    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, ForgetAndDisconnectService) {
    bool called = false;

    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        manager->onServicesChanged([&called, main_tid = thread_bundle.main_tid,
                                    loop_tid = thread_bundle.loop_tid](
                                       const auto& services) {
            called = true;
            const auto callback_tid = std::this_thread::get_id();
            EXPECT_NE(callback_tid, main_tid);
            EXPECT_NE(callback_tid, loop_tid);
            ASSERT_FALSE(services.empty()) << "No services returned";
            for (const auto& serv : services) {
                const auto props = serv->properties();
                const auto name = props.getName();
                const auto state = props.getState();

                if ((props.getError() != Error::None || props.isFavorite()) &&
                    props.getType() != ServType::Ethernet) {
                    std::cout << "Removing service: " << name << '\n';
                    serv->remove([serv, name, main_tid,
                                  loop_tid](bool success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success);
                        std::cout << "Service removed: " << name << '\n';
                        std::cout << serv->properties();
                    });
                } else if (state == State::Ready || state == State::Online) {
                    std::cout << "Disconnecting service: " << name << '\n';
                    serv->disconnect([serv, main_tid, loop_tid](bool success) {
                        const auto callback_tid = std::this_thread::get_id();
                        EXPECT_NE(callback_tid, main_tid);
                        EXPECT_NE(callback_tid, loop_tid);
                        EXPECT_TRUE(success);
                        std::cout << "Service disconnected: " << serv->objPath()
                                  << '\n';
                        std::cout << serv->properties();
                    });
                }
            }
        });
    }

    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
}

TEST(Connman, ConnectWifi) {
    bool called = false;
    bool called_request_input = false;
    {
        const ThreadBundle thread_bundle;
        const Connman connman;
        const auto manager = connman.manager();

        manager->onRequestInputPassphrase(
            [&called_request_input, main_tid = thread_bundle.main_tid,
             loop_tid = thread_bundle.loop_tid](auto service) -> auto {
                const auto callback_tid = std::this_thread::get_id();
                EXPECT_NE(callback_tid, main_tid);
                EXPECT_NE(callback_tid, loop_tid);
                called_request_input = true;
                std::cout << "Requesting input passphrase for service: "
                          << service->properties().getName() << '\n';
                const auto name = service->properties().getName();
                EXPECT_EQ(name, "connmantest");
                return std::pair<bool, std::string>{true, "amaruladev"};
            });

        manager->onServicesChanged([&called, manager,
                                    main_tid = thread_bundle.main_tid,
                                    loop_tid = thread_bundle.loop_tid](
                                       const auto& services) {
            const auto callback_tid = std::this_thread::get_id();
            EXPECT_NE(callback_tid, main_tid);
            EXPECT_NE(callback_tid, loop_tid);
            called = true;
            ASSERT_FALSE(services.empty()) << "No services returned";

            for (const auto& serv : services) {
                const auto props = serv->properties();
                std::cout << "Service: " << props.getName() << "\n";
                const auto name = props.getName();
                const auto state = props.getState();

                if (name == "connmantest") {
                    std::cout << "Test wifi found\n";

                    if (state == State::Idle) {
                        std::cout << "Connecting to service: " << name << '\n';
                        std::cout << props;
                        serv->onPropertyChanged(
                            [main_tid, loop_tid](const auto& properties) {
                                const auto callback_tid =
                                    std::this_thread::get_id();
                                EXPECT_NE(callback_tid, main_tid);
                                EXPECT_NE(callback_tid, loop_tid);
                                std::cout << "onPropertyChange:\n";
                                std::cout << properties;
                            });
                        manager->registerAgent(
                            manager->internalAgentPath(),
                            [serv, manager, main_tid,
                             loop_tid](const auto success) {
                                const auto callback_tid =
                                    std::this_thread::get_id();
                                EXPECT_NE(callback_tid, main_tid);
                                EXPECT_NE(callback_tid, loop_tid);
                                EXPECT_TRUE(success);
                                serv->connect([serv, manager, main_tid,
                                               loop_tid](bool success) {
                                    const auto callback_tid =
                                        std::this_thread::get_id();
                                    EXPECT_NE(callback_tid, main_tid);
                                    EXPECT_NE(callback_tid, loop_tid);
                                    EXPECT_TRUE(success);
                                    std::cout
                                        << "Service connected successfully: "
                                        << success << '\n';
                                    std::cout << serv->properties();
                                    manager->unregisterAgent(
                                        manager->internalAgentPath());
                                });
                            });
                    }

                    break;
                }
            }
        });

        manager->onTechnologiesChanged([](const auto& technologies) {
            for (const auto& tech : technologies) {
                const auto props = tech->properties();
                if (props.getType() == Type::Wifi) {
                    std::cout << "Scanning wifi technology with name: "
                              << props.getName() << "\n";
                    tech->scan([](bool success) { EXPECT_TRUE(success); });
                }
            }
        });
    }

    ASSERT_TRUE(called) << "ServicesChanged callback was never called";
    ASSERT_TRUE(called_request_input) << "Did not requested user input";
}
