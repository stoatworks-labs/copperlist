#pragma once

#include <FFGLSDK.h>

/**
	The host's GL state, put back as it was found.

	Resolume renders the rest of the composition with whatever a plugin leaves
	in the context, so a plugin that leaves blending off, a texture unit
	changed or the unpack alignment at 4 makes the *next* thing drawn look
	wrong, and the report names that thing, not this. The renderer used to
	"hand the context back" by setting each binding to 0 and the unpack
	alignment to 4, which is the default, not the host's.

	It also turns off the state that would eat the one triangle or the
	upload, should a host hand it over: blending, depth, culling and the
	scissor; and a pixel-unpack buffer, row length or skip, under which
	`glTexSubImage2D` reads its pointer as an offset into the host's buffer.

	The fleet's `HostGLState` pattern: capture on the way in, restore on the
	way out, whichever way out it is. `cptest --glstate` dirties all of it,
	draws, and compares.
*/
namespace copperlist
{
class HostGLState
{
public:
	/// `restore` false is the negative control for `cptest --glstate`: the
	/// state is still set up for the draw, but not put back.
	explicit HostGLState( bool restore = true ) : mRestore( restore )
	{
		glGetIntegerv( GL_VIEWPORT, mViewport );
		mBlend   = glIsEnabled( GL_BLEND );
		mDepth   = glIsEnabled( GL_DEPTH_TEST );
		mCull    = glIsEnabled( GL_CULL_FACE );
		mScissor = glIsEnabled( GL_SCISSOR_TEST );
		glGetIntegerv( GL_CURRENT_PROGRAM, &mProgram );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &mVao );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &mDrawFbo );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &mReadFbo );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &mActive );
		glGetIntegerv( GL_TEXTURE_BINDING_2D, &mActiveTexture );
		glActiveTexture( GL_TEXTURE0 );
		glGetIntegerv( GL_TEXTURE_BINDING_2D, &mUnit0Texture );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &mUnpackBuffer );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &mUnpackAlignment );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &mUnpackRowLength );
		glGetIntegerv( GL_UNPACK_SKIP_PIXELS, &mUnpackSkipPixels );
		glGetIntegerv( GL_UNPACK_SKIP_ROWS, &mUnpackSkipRows );

		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, 0 );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, 0 );
	}

	~HostGLState()
	{
		if( !mRestore )
			return;
		glViewport( mViewport[ 0 ], mViewport[ 1 ], mViewport[ 2 ], mViewport[ 3 ] );
		Set( GL_BLEND, mBlend );
		Set( GL_DEPTH_TEST, mDepth );
		Set( GL_CULL_FACE, mCull );
		Set( GL_SCISSOR_TEST, mScissor );
		glUseProgram( static_cast< GLuint >( mProgram ) );
		glBindVertexArray( static_cast< GLuint >( mVao ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( mDrawFbo ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( mReadFbo ) );
		// Unit 0 first, then the host's active unit, so that when they are
		// the same unit the active one's binding is the one that stands.
		glActiveTexture( GL_TEXTURE0 );
		glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( mUnit0Texture ) );
		glActiveTexture( static_cast< GLenum >( mActive ) );
		glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( mActiveTexture ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( mUnpackBuffer ) );
		glPixelStorei( GL_UNPACK_ALIGNMENT, mUnpackAlignment );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, mUnpackRowLength );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, mUnpackSkipPixels );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, mUnpackSkipRows );
	}

	HostGLState( const HostGLState& )            = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void Set( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}

	bool      mRestore;
	GLint     mViewport[ 4 ] = {};
	GLboolean mBlend = GL_FALSE, mDepth = GL_FALSE, mCull = GL_FALSE, mScissor = GL_FALSE;
	GLint     mProgram = 0, mVao = 0, mDrawFbo = 0, mReadFbo = 0;
	GLint     mActive = GL_TEXTURE0, mActiveTexture = 0, mUnit0Texture = 0;
	GLint     mUnpackBuffer = 0, mUnpackAlignment = 4, mUnpackRowLength = 0, mUnpackSkipPixels = 0, mUnpackSkipRows = 0;
};

} // namespace copperlist
