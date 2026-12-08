// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#pragma once

#include "VAmiga.h"
#include "utl/concurrency.h"
#include <map>
#include <mutex>

namespace vamiga {

struct SyntaxError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// The message listener
void process(const void *listener, Message msg, std::exception_ptr exception);

class Headless : Wakeable {

    static const char *selfTestScript[];
    static const char *smokeTestScript[];
    
    // Parsed command line arguments
    std::map<string,string> keys;

    // Return code
    int returnCode = 0;

    /* Outcome of all finished jobs of the main shell (true = failed). The
     * messages arrive on the emulator thread, possibly before the main thread
     * knows the id of its job. Hence, they are recorded rather than matched.
     */
    std::map<isize,bool> finishedJobs;

    // Indicates that the script has requested a shutdown
    bool aborted = false;

    // Protects the two variables above
    std::mutex jobLock;

    
    //
    // Launching
    //
    
public:

    // Main entry point
    int main(int argc, char *argv[]);

private:

    // Parses the command line arguments
    void parseArguments(int argc, char *argv[]);

    // Checks all command line arguments for conistency (may throw)
    void checkArguments();

    // Runs a RetroShell script
    void runScript(const char **script);
    void runScript(const fs::path &path);

    
    //
    // Running
    //

public:
    
    // Reports size information
    void reportSize();

    // Processes an incoming message
    void process(Message msg);
};


}
