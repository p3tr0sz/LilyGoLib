#include "mesh_files.h"

#include "hw_config.h"

namespace mesh {

namespace {

class ConfigFile final : public TextFile {
public:
    explicit ConfigFile(const char *name) : name_(name) {}

    bool read(std::string &text) const override { return hw_config_read(name_, text); }
    bool exists() const override { return hw_config_exists(name_); }
    bool write(const std::string &text) const override { return hw_config_write(name_, text); }

private:
    const char *const name_;
};

}   // namespace

const TextFile &names_file()
{
    static const ConfigFile file("mesh.json");
    return file;
}

const TextFile &history_file()
{
    static const ConfigFile file("mesh-history.txt");
    return file;
}

}   // namespace mesh
