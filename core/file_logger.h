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
         * The previous log is rotated to client.log.1 once it exceeds 5 MB.
         * Returns false and sets @p error when the file cannot be opened; the
         * existing message handler is left untouched in that case.
         */
        bool initializeFileLogging(QString *error = nullptr);

        /** Restore the default handler and close the log file. */
        void shutdownFileLogging();
    }
}

#endif
