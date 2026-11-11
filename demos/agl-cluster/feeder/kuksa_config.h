/*!
*\file kuksa_config.h
*\brief Where the KUKSA.val databroker is and how to authenticate -- a port of
*       lib/config.dart (KuksaConfig, readKuksaConfig, kuksaConfigProvider)
*
* The same files, read in the same order, so the feeder connects exactly as
* the Flutter dashboard does and reuses its token:
*   1. $XDG_CONFIG_HOME/AGL/kuksa.toml, else /etc/xdg/AGL/kuksa.toml
*   2. $XDG_CONFIG_HOME/AGL/flutter-cluster-dashboard/kuksa.toml,
*      else /etc/xdg/AGL/flutter-cluster-dashboard/kuksa.toml
* Keys: hostname, port, authorization (a token, or a path starting with "/"
* to a file holding one), use-tls, ca-certificate, tls-server-name.
*/
#pragma once

#include <string>

struct KuksaConfig
{
    std::string hostname = "localhost";
    int         port = 55555;
    std::string authorizationFile;
    std::string authorization;
    bool        useTls = false;
    std::string caCertificateFile = "/etc/kuksa-val/CA.pem";
    std::string readCaCertificateFile;
    std::string caCertificate;
    std::string tlsServerName;

    /// @brief kuksaConfigProvider: the defaults, then the global file, then
    ///        the dashboard's file
    static KuksaConfig load();

    /// @brief readKuksaConfig: overlay one file onto this config. A file that
    ///        cannot be read leaves the config as it was
    void read(const std::string& configFilePath);
};
