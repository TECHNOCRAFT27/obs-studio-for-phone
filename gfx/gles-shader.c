#include "gles-shader.h"

#include <GLES3/gl3.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char ES_VERSION_LINE[] = "#version 300 es\n";
static const char ES_PRECISION[] = "precision highp float;\n"
				   "precision highp int;\n";
static const char FRAG_OUT[] = "out vec4 frag_color;\n";

struct buffer {
	char *data;
	size_t len;
	size_t cap;
};

static bool buf_reserve(struct buffer *b, size_t extra)
{
	size_t need = b->len + extra + 1;
	char *p;

	if (need <= b->cap)
		return true;
	if (b->cap == 0)
		b->cap = 256;
	while (b->cap < need)
		b->cap *= 2;
	p = realloc(b->data, b->cap);
	if (!p)
		return false;
	b->data = p;
	return true;
}

static bool buf_append(struct buffer *b, const char *s, size_t n)
{
	if (!buf_reserve(b, n))
		return false;
	memcpy(b->data + b->len, s, n);
	b->len += n;
	b->data[b->len] = '\0';
	return true;
}

static bool buf_str(struct buffer *b, const char *s)
{
	return buf_append(b, s, strlen(s));
}

static bool is_ident_char(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
	       (c >= '0' && c <= '9') || c == '_';
}

struct rewrite {
	const char *from;
	const char *to;
};

/*
 * Rewrites identifiers in a source segment. `stage` selects where `varying`
 * goes: fragment shaders receive `in`, vertex shaders emit `out`.
 */
static bool rewrite_tokens(struct buffer *out, const char *src, size_t len,
			   enum mobile_glsl_stage stage)
{
	static const struct rewrite common[] = {
		{"texture2DProj", "textureProj"},
		{"texture2D", "texture"},
		{"textureCube", "texture"},
		{"texture3D", "texture"},
		{"gl_FragColor", "frag_color"},
	};
	const char *varying_to =
		stage == MOBILE_GLSL_VERTEX ? "out" : "in";
	const char *attribute_to =
		stage == MOBILE_GLSL_VERTEX ? "in" : "attribute";
	size_t i = 0;

	while (i < len) {
		/* Comment or string: copy verbatim. */
		if (src[i] == '/' && i + 1 < len && src[i + 1] == '/') {
			size_t start = i;
			while (i < len && src[i] != '\n')
				i++;
			if (!buf_append(out, src + start, i - start))
				return false;
			continue;
		}
		if (src[i] == '/' && i + 1 < len && src[i + 1] == '*') {
			size_t start = i;
			i += 2;
			while (i + 1 < len && !(src[i] == '*' && src[i + 1] == '/'))
				i++;
			if (i + 1 < len)
				i += 2;
			if (!buf_append(out, src + start, i - start))
				return false;
			continue;
		}
		if (src[i] == '"' || src[i] == '\'') {
			char quote = src[i];
			size_t start = i++;
			while (i < len && src[i] != quote) {
				if (src[i] == '\\' && i + 1 < len)
					i++;
				i++;
			}
			if (i < len)
				i++;
			if (!buf_append(out, src + start, i - start))
				return false;
			continue;
		}

		if (is_ident_char(src[i]) &&
		    !(i > 0 && is_ident_char(src[i - 1]))) {
			size_t start = i;
			bool replaced = false;

			while (i < len && is_ident_char(src[i]))
				i++;

			{
				size_t n = i - start;
				size_t k;

				if (n == 7 && memcmp(src + start, "varying", 7) == 0) {
					if (!buf_str(out, varying_to))
						return false;
					replaced = true;
				} else if (n == 9 &&
					   memcmp(src + start, "attribute", 9) == 0) {
					if (!buf_str(out, attribute_to))
						return false;
					replaced = true;
				}
				for (k = 0; !replaced && k < sizeof(common) / sizeof(common[0]); k++) {
					size_t fn = strlen(common[k].from);
					if (n == fn &&
					    memcmp(src + start, common[k].from, fn) == 0) {
						if (!buf_str(out, common[k].to))
							return false;
						replaced = true;
					}
				}
				if (!replaced && !buf_append(out, src + start, n))
					return false;
			}
			continue;
		}

		if (!buf_append(out, src + i, 1))
			return false;
		i++;
	}
	return true;
}

/*
 * Token-aware search: identifiers inside comments and strings do not count, so
 * a shader that merely mentions "precision" in a comment still gets the real
 * declaration.
 */
static bool contains_token(const char *s, const char *word)
{
	size_t n, i = 0, len;

	if (!s)
		return false;
	n = strlen(word);
	len = strlen(s);

	while (i < len) {
		if (s[i] == '/' && i + 1 < len && s[i + 1] == '/') {
			while (i < len && s[i] != '\n')
				i++;
			continue;
		}
		if (s[i] == '/' && i + 1 < len && s[i + 1] == '*') {
			i += 2;
			while (i + 1 < len && !(s[i] == '*' && s[i + 1] == '/'))
				i++;
			i = (i + 1 < len) ? i + 2 : len;
			continue;
		}
		if (s[i] == '"' || s[i] == '\'') {
			char quote = s[i++];
			while (i < len && s[i] != quote) {
				if (s[i] == '\\' && i + 1 < len)
					i++;
				i++;
			}
			if (i < len)
				i++;
			continue;
		}

		if (is_ident_char(s[i]) &&
		    !(i > 0 && is_ident_char(s[i - 1]))) {
			size_t start = i;
			while (i < len && is_ident_char(s[i]))
				i++;
			if (i - start == n && memcmp(s + start, word, n) == 0)
				return true;
			continue;
		}
		i++;
	}
	return false;
}

/*
 * Offset just past the leading preprocessor block (#extension/#define/...).
 * Declarations must not be inserted before it: GLSL requires #extension to
 * precede any real statement.
 */
static size_t leading_directives_end(const char *s)
{
	size_t i = 0, end = 0, len = strlen(s);

	while (i < len) {
		size_t line_start = i;
		bool directive;

		while (i < len && (s[i] == ' ' || s[i] == '\t'))
			i++;
		directive = i < len && s[i] == '#';
		while (i < len && s[i] != '\n')
			i++;
		if (i < len)
			i++;
		if (!directive)
			break;
		end = i;
		(void)line_start;
	}
	return end;
}

char *mobile_glsl_to_es(const char *source, enum mobile_glsl_stage stage)
{
	struct buffer body = {0};
	struct buffer out = {0};
	const char *rest = source;
	const char *newline;
	size_t prologue = 0;
	bool need_frag_out;
	char *result;
	const char *first = source;

	if (!source)
		return NULL;

	while (*first == ' ' || *first == '\t' || *first == '\r' ||
	       *first == '\n')
		first++;
	if (strncmp(first, "#version", 8) == 0) {
		newline = strchr(first, '\n');
		if (newline)
			rest = newline + 1;
		else
			rest += strlen(rest);
	}

	if (!rewrite_tokens(&body, rest, strlen(rest), stage)) {
		free(body.data);
		return NULL;
	}

	prologue = leading_directives_end(body.data ? body.data : "");
	need_frag_out = stage == MOBILE_GLSL_FRAGMENT &&
			contains_token(body.data, "frag_color") &&
			!contains_token(body.data, "out") &&
			!contains_token(body.data, "layout");

	if (!buf_str(&out, ES_VERSION_LINE) ||
	    !buf_append(&out, body.data ? body.data : "", prologue) ||
	    (!contains_token(body.data, "precision") &&
	     !buf_str(&out, ES_PRECISION)) ||
	    (need_frag_out && !buf_str(&out, FRAG_OUT)) ||
	    !buf_append(&out,
			(body.data ? body.data : "") + prologue,
			body.len - prologue)) {
		free(out.data);
		free(body.data);
		return NULL;
	}

	free(body.data);
	result = out.data;
	return result;
}

unsigned int mobile_glsl_compile(unsigned int type, const char *source,
				 char *log, size_t log_size)
{
	unsigned int shader = glCreateShader(type);
	GLint ok = 0;

	if (log && log_size)
		log[0] = '\0';
	if (!shader) {
		if (log && log_size)
			snprintf(log, log_size, "glCreateShader failed");
		return 0;
	}

	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		if (log && log_size)
			glGetShaderInfoLog(shader, (GLsizei)log_size, NULL, log);
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

unsigned int mobile_glsl_link(unsigned int vertex, unsigned int fragment,
			      char *log, size_t log_size)
{
	unsigned int program = glCreateProgram();
	GLint ok = 0;

	if (log && log_size)
		log[0] = '\0';
	if (!program) {
		if (log && log_size)
			snprintf(log, log_size, "glCreateProgram failed");
		return 0;
	}

	glAttachShader(program, vertex);
	glAttachShader(program, fragment);
	glLinkProgram(program);
	glGetProgramiv(program, GL_LINK_STATUS, &ok);
	if (!ok) {
		if (log && log_size)
			glGetProgramInfoLog(program, (GLsizei)log_size, NULL,
					    log);
		glDeleteProgram(program);
		return 0;
	}
	return program;
}
