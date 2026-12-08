#ifndef VUPRS_CLIENT_FILE_LOGGER_H
#define VUPRS_CLIENT_FILE_LOGGER_H

#include <QString>

namespace vuprs
{
    namespace client
    {
        /** Per-user log file, e.g. %LOCALAPPDATA%/VUPRS/VUPRS Client/logs/client.log. */
        QString logFilePath();

        /**
         * @brief Install a Qt message handler that appends to the log file.
         *
         * Logs rotate at 5 MB into client-YYYYMMDD-HHmmss-zzz.log files and
         * only the newest 10 archives are kept. Returns false and sets @p error
         * when the file cannot be opened; the existing handler is left untouched.
         */
        bool initializeFileLogging(QString *error = nullptr);

        /** Restore the default handler and close the log file. */
        void shutdownFileLogging();
    }
}

#endif
