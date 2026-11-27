// Copyright (C) 2016 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:critical reason:enables-debug-framework

#include "qqmldebug.h"
#include "qqmldebugconnector_p.h"
#include "qqmldebugserviceinterfaces_p.h"

#include <private/qqmlengine_p.h>
#include <private/qv4compileddata_p.h>

#include <QByteArray>

#include <atomic>
#include <cstdio>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

QT_REQUIRE_CONFIG(qml_debug);

QT_BEGIN_NAMESPACE

#if __cplusplus >= 202002L
# define Q_ATOMIC_FLAG_INIT {}
#else
# define Q_ATOMIC_FLAG_INIT ATOMIC_FLAG_INIT // deprecated in C++20
#endif

/*!
   \class QQmlDebuggingEnabler
   \inmodule QtQml
   \brief The QQmlDebuggingEnabler class provides methods to enable debugging or profiling.

   Usually QML debugging and profiling is enabled by passing
   \c{QT_ENABLE_QML_DEBUG} via CMake or \c{CONFIG+=qml_debug} via qmake when
   building your application. At run time, the application generally parses
   any \c{-qmljsdebugger} command line arguments to actually start debugging
   or profiling.

   You can instead handle these tasks manually by using the methods in this
   class.
 */

Q_CONSTINIT static std::atomic_flag s_printedWarning = Q_ATOMIC_FLAG_INIT;

/*!
   Enable debugging or profiling. If \a printWarning is \c{true}, print the
   following warning to stderr:

   \badcode
   QML debugging is enabled. Only use this in a safe environment.
   \endcode

   If \a printWarning is \c{false}, the warning gets suppressed. Then, nothing
   tells the user that debugging is enabled. Only suppress the warning if the
   application informs the user by other means, or if it runs in an
   environment where the exposure of the debug connectors is acceptable.

   This method needs to be called one way or another before starting a debug
   connector of any kind. Otherwise the connector will refuse to start.

   This method is automatically called at startup (with warnings enabled) if
   either:

   \list
   \li \c{QT_ENABLE_QML_DEBUG} is passed via CMake
   \li \c{CONFIG+=qml_debug} is passed via qmake
   \li \c{QT_QML_DEBUG} is passed to the compiler when it builds a file that
       includes \c{qqmldebug.h} directly or indirectly. Most public headers
       in QtQml include it.
   \endlist

   If \c{QT_QML_DEBUG_NO_WARNING} is passed to the compiler when it builds a
   file that includes \c{qqmldebug.h} directly or indirectly, the method is
   called with the warning suppressed instead.

   Calling the method explicitly from application code has exactly the same
   effect as passing any of the above defines, even if none of them were passed.
   The absence of the defines does not guarantee the absence of a debug
   connector.

   To make sure that an application cannot be debugged, build Qt with
   the \c{qml-debug} feature disabled or don't deploy the \c qmltooling plugins.

   \warning Never enable QML debugging in applications you deploy to production
   or run in an untrusted environment. The debug connectors do not authenticate
   or encrypt. Any peer that can reach an active connector gains control over
   the application. See \l {QML debugging infrastructure} for details.

   \sa startTcpDebugServer(), connectToLocalDebugger(), startDebugConnector()
 */
void QQmlDebuggingEnabler::enableDebugging(bool printWarning)
{
    if (printWarning && !s_printedWarning.test_and_set(std::memory_order_relaxed)) {
        QByteArray warning("QML debugging is enabled. Only use this in a safe environment.");
        if (qEnvironmentVariableIsSet("CLICOLOR_FORCE") || qEnvironmentVariableIsSet("QTC_RUN")
            || qEnvironmentVariableIsSet("VSCODE_CLI")) {
            warning = QByteArray("\033[38;2;255;0;0m") + warning + "\033[0m";
        }
        warning += '\n';
#ifdef Q_OS_WIN
        // Debuggers on Windows (except vscode) do not display the stderr output
        if (!qEnvironmentVariableIsSet("VSCODE_CLI"))
            OutputDebugStringA(warning);
#endif

        fprintf(stderr, "%s", warning.constData());
        fflush(stderr); // We really want to print this warning, even if stderr is buffered
    }
    QQmlEnginePrivate::qml_debugging_enabled.store(true, std::memory_order_relaxed);
}

#if QT_DEPRECATED_SINCE(6, 4)
/*!
   \internal
 */
QQmlDebuggingEnabler::QQmlDebuggingEnabler(bool printWarning)
{
    enableDebugging(printWarning);
};
#endif // QT_DEPRECATED_SINCE(6, 4)

/*!
 * Retrieves the plugin keys of the debugger services provided by default. The debugger services
 * enable a debug client to use a Qml/JavaScript debugger, in order to set breakpoints, pause
 * execution, evaluate expressions and similar debugging tasks.
 * \return List of plugin keys of default debugger services.
 */
QStringList QQmlDebuggingEnabler::debuggerServices()
{
    return {QV4DebugService::s_key, QQmlEngineDebugService::s_key, QDebugMessageService::s_key};
}

/*!
 * Retrieves the plugin keys of the inspector services provided by default. The inspector services
 * enable a debug client to use a visual inspector tool for Qt Quick.
 * \return List of plugin keys of default inspector services.
 */
QStringList QQmlDebuggingEnabler::inspectorServices()
{
    return {QQmlInspectorService::s_key};
}

/*!
 * Retrieves the names of the profiler services provided by default. The profiler services enable a
 * debug client to use a profiler and track the time taken by various QML and JavaScript constructs,
 * as well as the QtQuick SceneGraph.
 * \return List of plugin keys of default profiler services.
 */
QStringList QQmlDebuggingEnabler::profilerServices()
{
    return {QQmlProfilerService::s_key, QQmlEngineControlService::s_key, QDebugMessageService::s_key};
}

/*!
 * Retrieves the plugin keys of the debug services designed to be used with a native debugger. The
 * native debugger will communicate with these services by directly reading and writing the
 * application's memory.
 * \return List of plugin keys of debug services designed to be used with a native debugger.
 */
QStringList QQmlDebuggingEnabler::nativeDebuggerServices()
{
    return {QQmlNativeDebugService::s_key};
}

/*!
 * Restricts the services available from the debug connector. The connector will scan plugins in the
 * "qmltooling" subdirectory of the default plugin path. If this function is not called before the
 * debug connector is enabled, all services found that way will be available to any client. If this
 * function is called, only the services with plugin keys given in \a services will be available.
 *
 * Use this method to disable debugger and inspector services when profiling to get better
 * performance and more realistic profiles. The debugger service will put any JavaScript engine it
 * connects to into interpreted mode, disabling the JIT compiler.
 *
 * \warning A client connected to the debugger or inspector services can read and modify the state
 * of the application, evaluate arbitrary JavaScript in it, and thereby invoke any \c Q_INVOKABLE
 * method or slot, and change any property reachable from QML. Other services can leak data, replace
 * the application's QML files, inject input events, or stall the application. By default all
 * services found are loaded. Restricting the services reduces this exposure, but whoever can reach
 * the debug connector can still use all services that are enabled. See
 * \l {QML debugging infrastructure} for the exposure of each transport.
 *
 * \sa debuggerServices(), profilerServices(), inspectorServices()
 */
void QQmlDebuggingEnabler::setServices(const QStringList &services)
{
    QQmlDebugConnector::setServices(services);
}

/*!
 * \enum QQmlDebuggingEnabler::StartMode
 *
 * Defines the debug connector's start behavior. You can interrupt QML engines starting while a
 * debug client is connecting, in order to set breakpoints in or profile startup code.
 *
 * \value DoNotWaitForClient Run any QML engines as usual while the debug services are connecting.
 * \value WaitForClient      If a QML engine starts while the debug services are connecting,
 *                           interrupt it until they are done.
 */

/*!
 * Enables debugging for QML engines created after calling this function. The debug connector will
 * listen on \a port at \a hostName and block the QML engine until it receives a connection if
 * \a mode is \c WaitForClient. If \a mode is not specified it won't block and if \a hostName is not
 * specified it will listen on all available interfaces. You can only start one debug connector at a
 * time. A debug connector may have already been started if the -qmljsdebugger= command line
 * argument was given. This method returns \c true if a new debug connector was successfully
 * started, or \c false otherwise.
 *
 * \warning Any host that can reach \a port on the interface given by \a hostName can connect and
 * use all enabled services, including evaluating JavaScript in the application. Listening on all
 * interfaces, which is the default and also the fallback if \a hostName is not a valid IP address,
 * exposes the application to the whole network. Pass a loopback address such as \c 127.0.0.1 if the
 * debugger runs on the same machine, and see \l {QML debugging infrastructure}.
 */
bool QQmlDebuggingEnabler::startTcpDebugServer(int port, StartMode mode, const QString &hostName)
{
    QVariantHash configuration;
    configuration[QLatin1String("portFrom")] = configuration[QLatin1String("portTo")] = port;
    configuration[QLatin1String("block")] = (mode == WaitForClient);
    configuration[QLatin1String("hostAddress")] = hostName;
    return startDebugConnector(QLatin1String("QQmlDebugServer"), configuration);
}

/*!
 * \since 5.6
 *
 * Enables debugging for QML engines created after calling this function. The debug connector will
 * connect to a debugger waiting on a local socket at the given \a socketFileName and block the QML
 * engine until the connection is established if \a mode is \c WaitForClient. If \a mode is not
 * specified it will not block. You can only start one debug connector at a time. A debug connector
 * may have already been started if the -qmljsdebugger= command line argument was given. This method
 * returns \c true if a new debug connector was successfully started, or \c false otherwise.
 *
 * \warning The application connects out to whatever is listening on \a socketFileName and grants
 * it control over all enabled services. Whoever can create or replace that socket, which depends
 * on the permissions of the socket's directory, can take over the application. Use a location
 * only the debugging user can write to. See \l {QML debugging infrastructure}.
 */
bool QQmlDebuggingEnabler::connectToLocalDebugger(const QString &socketFileName, StartMode mode)
{
    QVariantHash configuration;
    configuration[QLatin1String("fileName")] = socketFileName;
    configuration[QLatin1String("block")] = (mode == WaitForClient);
    return startDebugConnector(QLatin1String("QQmlDebugServer"), configuration);
}

/*!
 * \since 5.7
 *
 * Enables debugging for QML engines created after calling this function. A debug connector plugin
 * specified by \a pluginName will be loaded and started using the given \a configuration. Supported
 * configuration entries and their semantics depend on the plugin being loaded. You can only start
 * one debug connector at a time. A debug connector may have already been started if the
 * -qmljsdebugger= command line argument was given. This method returns \c true if a new debug
 * connector was successfully started, or \c false otherwise.
 *
 * \warning Whether and how clients are authenticated, and who can reach the connector, is up to
 * the plugin. Do not assume that a connector plugin restricts access. The common ones don't. See
 * \l {QML debugging infrastructure}.
 */
bool QQmlDebuggingEnabler::startDebugConnector(const QString &pluginName,
                                               const QVariantHash &configuration)
{
    QQmlDebugConnector::setPluginKey(pluginName);
    QQmlDebugConnector *connector = QQmlDebugConnector::instance();
    return connector ? connector->open(configuration) : false;
}

enum { HookCount = 4 };

// Only add to the end, and bump version if you do.
quintptr Q_QML_EXPORT qtDeclarativeHookData[] = {
    // Version of this Array. Bump if you add to end.
    2,

    // Number of entries in this array.
    HookCount,

    // TypeInformationVersion, an integral value, bumped whenever private
    // object sizes or member offsets that are used in Qt Creator's
    // data structure "pretty printing" change.
    4,

    // Version of the cache data.
    QV4_DATA_STRUCTURE_VERSION
};

Q_STATIC_ASSERT(HookCount == sizeof(qtDeclarativeHookData) / sizeof(qtDeclarativeHookData[0]));

QT_END_NAMESPACE
