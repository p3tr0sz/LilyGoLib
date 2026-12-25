/**
 * @file  app_closer.h
 * @brief How an open app asks the shell to close it, for example from its own Done button.
 *
 * UI thread only. The app closes a moment later, once its running code has returned, so the caller
 * may go on using its own members until then. Asking again does nothing.
 */
#pragma once

class AppCloser {
public:
    virtual void close() = 0;

protected:
    ~AppCloser() = default;
};
