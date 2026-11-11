/*!
*\file kuksa_config.cpp
*\brief KuksaConfig: config.dart's reader, with a TOML reader just large
*       enough for its flat `key = value` files
*/
#include "kuksa_config.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

namespace
{

const char* const globalConfigFilePath = "/etc/xdg/AGL/kuksa.toml";
const char* const appConfigFilePath    = "/etc/xdg/AGL/flutter-cluster-dashboard/kuksa.toml";

std::string trim(const std::string& s)
{
    const size_t b = s.find_first_not_of(" \t\r\n");
    const size_t e = s.find_last_not_of(" \t\r\n");
    return (b == std::string::npos) ? std::string() : s.substr(b, e - b + 1);
}

bool readFile(const std::string& path, std::string& out)
{
    std::ifstream in(path.c_str(), std::ios::binary);
    if(!in)
    {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

/// @brief Top-level `key = value` pairs; values keep their TOML spelling
///        except that a quoted string loses its quotes
bool parseToml(const std::string& path, std::map<std::string, std::string>& out)
{
    std::string text;
    if(!readFile(path, text))
    {
        return false;
    }

    std::istringstream lines(text);
    std::string line;
    while(std::getline(lines, line))
    {
        line = trim(line);
        if(line.empty() || (line[0] == '#') || (line[0] == '['))
        {
            continue;
        }
        const size_t eq = line.find('=');
        if(eq == std::string::npos)
        {
            continue;
        }
        const std::string key = trim(line.substr(0, eq));
        std::string value = trim(line.substr(eq + 1));
        if(!value.empty() && (value[0] == '"'))
        {
            const size_t close = value.find('"', 1);
            value = value.substr(1, (close == std::string::npos) ? std::string::npos : close - 1);
        }
        else
        {
            const size_t hash = value.find('#');
            if(hash != std::string::npos)
            {
                value = trim(value.substr(0, hash));
            }
        }
        out[key] = value;
    }

    return true;
}

} // end anonymous namespace

void KuksaConfig::read(const std::string& configFilePath)
{
    (void)std::printf("feeder: Reading KUKSA configuration %s\n", configFilePath.c_str());

    std::map<std::string, std::string> m;
    if(!parseToml(configFilePath, m))
    {
        return;
    }

    if(m.count("hostname") != 0U)
    {
        hostname = m["hostname"];
    }
    if(m.count("port") != 0U)
    {
        // a port number, 1 to 65535; anything else keeps the port so far
        const std::string& s = m["port"];
        char* end = NULL;
        const long v = std::strtol(s.c_str(), &end, 10);
        if((end != s.c_str()) && (*end == '\0') && (v >= 1L) && (v <= 65535L))
        {
            port = static_cast<int>(v);
        }
        else
        {
            (void)std::fprintf(stderr, "feeder: ERROR: %s: port \"%s\" is not a port number (1-65535); using %d\n",
                               configFilePath.c_str(), s.c_str(), port);
        }
    }
    if((m.count("authorization") != 0U) && !m["authorization"].empty())
    {
        const std::string s = m["authorization"];
        if(s[0] == '/')
        {
            authorizationFile = s;
            std::string token;
            if(readFile(s, token))
            {
                // gRPC metadata cannot carry the file's trailing newline
                authorization = trim(token);
            }
            else
            {
                (void)std::fprintf(stderr, "feeder: ERROR: Could not read authorization token file %s\n", s.c_str());
                authorization.clear();
            }
        }
        else
        {
            authorization = s;
        }
    }
    if(m.count("use-tls") != 0U)
    {
        const std::string v = m["use-tls"];
        if((v == "true") || (v == "false"))
        {
            useTls = (v == "true");
        }
    }
    if(m.count("ca-certificate") != 0U)
    {
        caCertificateFile = m["ca-certificate"];
    }
    if(!caCertificateFile.empty() && (caCertificateFile != readCaCertificateFile))
    {
        if(!readFile(caCertificateFile, caCertificate))
        {
            (void)std::fprintf(stderr, "feeder: ERROR: Could not read CA certificate file %s\n", caCertificateFile.c_str());
            caCertificate.clear();
        }
        readCaCertificateFile = caCertificateFile;
    }
    if(m.count("tls-server-name") != 0U)
    {
        tlsServerName = m["tls-server-name"];
    }
}

KuksaConfig KuksaConfig::load()
{
    KuksaConfig config;
    const char* configHome = std::getenv("XDG_CONFIG_HOME");

    // config.dart reads $XDG_CONFIG_HOME *instead of* /etc/xdg, so exporting
    // the variable loses the image's JWT and TLS settings. Read /etc/xdg first
    // and let $XDG_CONFIG_HOME override it (each read() layers over the last
    // and skips a missing file); with the variable unset this is config.dart.
    config.read(globalConfigFilePath);
    if((configHome != NULL) && (configHome[0] != '\0'))
    {
        config.read(std::string(configHome) + "/AGL/kuksa.toml");
    }
    config.read(appConfigFilePath);
    if((configHome != NULL) && (configHome[0] != '\0'))
    {
        config.read(std::string(configHome) + "/AGL/flutter-cluster-dashboard/kuksa.toml");
    }
    return config;
}
