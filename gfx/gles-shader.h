#pragma once

/*
 * GLSL for the mobile renderer.
 *
 * libobs' OpenGL backend emits desktop GLSL (`#version 330`). GLES 3.0 needs
 * `#version 300 es` plus precision qualifiers, and it rejects a handful of
 * desktop-only constructs. mobile_glsl_to_es() is the translation stage that
 * sits between the effect emitter and glShaderSource().
 *
 * It is a source rewriter, not a compiler: comments and string literals are
 * copied verbatim, identifiers are rewritten only at word boundaries.
 *
 * Known limits (documented on purpose, exercised by tests):
 *   - `gl_FragData[N]` is not rewritten;
 *   - `#extension GL_ARB_*` directives are left in place (drivers ignore them);
 *   - layout/geometry/tessellation stages are out of scope for GLES 3.0.
 */

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mobile_glsl_stage {
	MOBILE_GLSL_VERTEX,
	MOBILE_GLSL_FRAGMENT,
};

/*
 * Compiles one shader stage. Returns 0 on failure and always fills `log`
 * (NUL-terminated) when log/log_size are valid.
 */
unsigned int mobile_glsl_compile(unsigned int type, const char *source,
				 char *log, size_t log_size);

/* Links a program from two compiled shaders; returns 0 on failure. */
unsigned int mobile_glsl_link(unsigned int vertex, unsigned int fragment,
			      char *log, size_t log_size);

/*
 * Rewrites desktop GLSL to GLSL ES 3.00. Returns a heap string the caller
 * frees, or NULL on allocation failure. `source` must be NUL-terminated.
 */
char *mobile_glsl_to_es(const char *source, enum mobile_glsl_stage stage);

#ifdef __cplusplus
}
#endif
