#include "Diag.h"

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <map>
#include <mutex>

#if defined( _WIN32 )
	#include <windows.h>
#else
	#include <sys/stat.h>
#endif

namespace copperlist::diag
{
namespace
{
constexpr const char* kAppName = "copperlist";

std::mutex g_mutex;
std::string g_path;
bool g_ready = false;

/// Last message logged under each key, for stateChanged. A handful of keys for
/// the life of the process -- there is no eviction because there is nothing to
/// evict.
std::map< std::string, std::string > g_lastState;

std::string environmentVariable( const char* name )
{
	const char* value = std::getenv( name );
	return value ? std::string( value ) : std::string();
}

std::string homeDirectory()
{
#if defined( _WIN32 )
	std::string local = environmentVariable( "LOCALAPPDATA" );
	if( !local.empty() )
		return local;
	return environmentVariable( "USERPROFILE" );
#else
	return environmentVariable( "HOME" );
#endif
}

/// Same locations the rest of the fleet uses, so one folder holds everything.
std::string logDirectory()
{
	const std::string override_ = environmentVariable( "COPPERLIST_LOG_DIR" );
	if( !override_.empty() )
		return override_;

	const std::string home = homeDirectory();
#if defined( _WIN32 )
	return home + "\\" + kAppName + "\\logs";
#elif defined( __APPLE__ )
	return home + "/Library/Logs/" + kAppName;
#else
	const std::string state = environmentVariable( "XDG_STATE_HOME" );
	return ( state.empty() ? home + "/.local/state" : state ) + "/" + kAppName + "/logs";
#endif
}

void createDirectories( const std::string& path )
{
#if defined( _WIN32 )
	std::string partial;
	for( char c : path )
	{
		partial += c;
		if( c == '\\' || c == '/' )
			CreateDirectoryA( partial.c_str(), nullptr );
	}
	CreateDirectoryA( path.c_str(), nullptr );
#else
	// mkdir(2) a component at a time, as `mkdir -p` does, and no shell. This
	// runs in InitGL, on the host's render thread: std::system forked
	// Resolume to run `mkdir -p '<path>'` (3-8 ms), and a quote in the path
	// -- a $HOME of /Users/o'brien -- ended the quoted string early, so the
	// folder was never made and nothing was ever logged. `cptest --diag`.
	for( size_t slash = path.find( '/', 1 ); slash != std::string::npos; slash = path.find( '/', slash + 1 ) )
		(void)::mkdir( path.substr( 0, slash ).c_str(), 0755 );
	(void)::mkdir( path.c_str(), 0755 );
#endif
}

std::string timestamp( const char* format )
{
	const std::time_t now = std::time( nullptr );
	std::tm local {};
#if defined( _WIN32 )
	localtime_s( &local, &now );
#else
	localtime_r( &now, &local );
#endif
	char buffer[ 64 ] {};
	std::strftime( buffer, sizeof( buffer ), format, &local );
	return buffer;
}

void write( const char* level, const std::string& message )
{
	std::lock_guard<std::mutex> lock( g_mutex );
	if( !g_ready )
		return;

	// Opened and closed per line rather than held open. An effect logs a
	// handful of lines per session, and a plugin holding a file handle open
	// for the life of the host is a worse trade than the open() cost. It also
	// means nothing is buffered when the host exits.
	std::ofstream file( g_path, std::ios::app );
	if( !file )
		return;
	file << timestamp( "%Y-%m-%dT%H:%M:%S" ) << " " << level << " " << kAppName << ": " << message
		 << std::endl;
}
} // namespace

void init()
{
	{
		std::lock_guard<std::mutex> lock( g_mutex );
		if( g_ready )
			return;

		const std::string directory = logDirectory();
		createDirectories( directory );
#if defined( _WIN32 )
		g_path = directory + "\\" + kAppName + "." + timestamp( "%Y-%m-%d" ) + ".log";
#else
		g_path = directory + "/" + kAppName + "." + timestamp( "%Y-%m-%d" ) + ".log";
#endif
		g_ready = true;
	}

	info( std::string( "plugin loaded build=" ) + __DATE__ + " " + __TIME__ );
}

void info( const std::string& message )
{
	write( "INFO ", message );
}

void warn( const std::string& message )
{
	write( "WARN ", message );
}

void error( const std::string& message )
{
	write( "ERROR", message );
}

void stateChanged( const std::string& key, const std::string& message )
{
	{
		std::lock_guard<std::mutex> lock( g_mutex );
		auto it = g_lastState.find( key );
		if( it != g_lastState.end() && it->second == message )
			return;
		g_lastState[ key ] = message;
	}
	info( message );
}

std::string logPath()
{
	std::lock_guard<std::mutex> lock( g_mutex );
	return g_path;
}

} // namespace copperlist::diag
