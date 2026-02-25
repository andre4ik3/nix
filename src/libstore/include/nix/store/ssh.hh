#pragma once
///@file

#include "nix/util/ref.hh"
#include "nix/util/sync.hh"
#include "nix/util/url.hh"
#include "nix/util/processes.hh"
#include "nix/util/file-system.hh"

namespace nix {

OsStrings getNixSshOpts();

class SSHMaster
{
private:

    ParsedURL::Authority authority;
    std::string hostnameAndUser;
    bool fakeSSH;
    const std::optional<std::filesystem::path> keyFile;
    /**
     * Raw bytes, not Base64 encoding.
     */
    const std::string sshPublicHostKey;
    const bool compress;
    const Descriptor logFD;

    /**
     * Temporary directory for the known hosts file, only created if
     * we have a public host key.
     */
    const std::shared_ptr<const AutoDelete> tmpDir;

    /**
     * Known hosts file containing `sshPublicHostKey`, if set.
     */
    const std::optional<std::filesystem::path> knownHostsFile;

    void addCommonSSHOpts(OsStrings & args);

public:

    SSHMaster(
        const ParsedURL::Authority & authority,
        std::optional<std::filesystem::path> keyFile,
        std::string_view sshPublicHostKey,
        bool compress,
        Descriptor logFD = INVALID_DESCRIPTOR);

    /**
     * Not copyable or movable, since the cleanup registry (see
     * `ssh.cc`) refers to it by address.
     */
    SSHMaster(const SSHMaster &) = delete;
    SSHMaster(SSHMaster &&) = delete;

    ~SSHMaster();

    struct Connection
    {
#ifndef _WIN32 // TODO re-enable on Windows, once we can start processes.
        Pid sshPid;
#endif
        AutoCloseFD out, in;

        /**
         * Try to set the buffer size in both directions to the
         * designated amount, if possible. If not possible, does
         * nothing.
         *
         * Current implementation is to use `fcntl` with `F_SETPIPE_SZ`,
         * which is Linux-only. For this implementation, `size` must
         * convertible to an `int`. In other words, it must be within
         * `[0, INT_MAX]`.
         */
        void trySetBufferSize(size_t size);
    };

    /**
     * @param command The command (arg vector) to execute.
     *
     * @param extraSshArgs Extra arguments to pass to SSH (not the command to
     * execute). Will not be used when "fake SSHing" to the local
     * machine.
     */
    std::unique_ptr<Connection> startCommand(OsStrings && command, OsStrings && extraSshArgs = {});
};

} // namespace nix
