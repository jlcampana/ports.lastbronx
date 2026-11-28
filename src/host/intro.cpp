// La intro de Saturn (intro.h). pl_mpeg (third_party/pl_mpeg, MIT) decodifica el MPEG-1 y el MP2.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define PL_MPEG_IMPLEMENTATION
#include "../../third_party/pl_mpeg/pl_mpeg.h"
#include "intro.h"
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <vector>

namespace intro {

std::string find(const std::string &assets, const std::string &data)
{
	for (const std::string &f : { data + "/intro.mpg", assets + "/video/intro.mpg" })
		if (FILE *h = fopen(f.c_str(), "rb")) { fclose(h); return f; }
	return "";
}

// La fuente del HUD (STAGE 1, FREE PLAY, PRESS START BUTTON): letras de 8x16, dos tiles de 8x8 del
// generador de tiles, el de arriba y el de abajo, compartidos entre letras. Los tiles 0x500-0x65b vienen
// de la ROM de datos (0x02a06150 en el mapa de la placa, 32 bytes cada uno, 4 bits por píxel); los
// códigos de cada letra son la tabla que el juego monta en 0x56c1a0 (A-Z, la rutina 0x2bdf8). Los
// colores, los del juego en un combate: del naranja (1) al amarillo (8) y el borde (9).
namespace {
constexpr uint32_t FONT_AT = 0x02a06150, FONT_FIRST = 0x500;
constexpr uint16_t FONT[26][2] = {
	{ 0x5d5, 0x630 }, { 0x623, 0x631 }, { 0x543, 0x632 }, { 0x544, 0x633 }, { 0x624, 0x634 }, { 0x625, 0x635 },
	{ 0x626, 0x636 }, { 0x627, 0x637 }, { 0x628, 0x638 }, { 0x629, 0x639 }, { 0x62a, 0x63a }, { 0x565, 0x63b },
	{ 0x62b, 0x63c }, { 0x62c, 0x592 }, { 0x5d5, 0x5b5 }, { 0x544, 0x56a }, { 0x512, 0x63d }, { 0x544, 0x553 },
	{ 0x5a5, 0x5b4 }, { 0x572, 0x57f }, { 0x588, 0x5b5 }, { 0x588, 0x5b6 }, { 0x62d, 0x63e }, { 0x62e, 0x63f },
	{ 0x588, 0x640 }, { 0x62f, 0x641 } };
constexpr uint32_t FONT_RGB[16] = { 0, 0xa93d00, 0xa94500, 0xa95500, 0xa95c00, 0xa96a00, 0xa97200, 0xa98200, 0xa99100, 0x000025,
	0, 0, 0, 0, 0, 0 };
}

caption game_text(const std::string &text, const std::function<uint32_t(uint32_t)> &rom32)
{
	caption c;
	c.w = int(text.size()) * 8;
	c.h = 16;
	c.rgba.assign(size_t(c.w) * c.h, 0);
	bool any = false;
	for (size_t i = 0; i < text.size(); i++) {
		const char ch = text[i];
		if (ch < 'A' || ch > 'Z') continue;
		for (int half = 0; half < 2; half++) {
			const uint32_t code = FONT[ch - 'A'][half];
			for (int y = 0; y < 8; y++) {
				// (una fila: 8 píxeles de 4 bits en dos palabras de 16, la alta primero, como la RAM de caracteres)
				const uint32_t a = FONT_AT + (code - FONT_FIRST) * 32 + y * 4;
				const uint32_t w = rom32(a);
				const uint32_t row = (w & 0xffff) << 16 | w >> 16;
				for (int x = 0; x < 8; x++) {
					const uint32_t v = (row >> (28 - 4 * x)) & 15;
					if (!v || v > 9) continue;
					c.rgba[size_t(half * 8 + y) * c.w + i * 8 + x] = 0xff000000u | FONT_RGB[v];
					any = true;
				}
			}
		}
	}
	if (!any) c = {};
	return c;
}

namespace {
struct ctx {
	SDL_Texture *tex = nullptr;
	SDL_AudioStream *audio = nullptr;
	bool drawn = false;
};
void on_video(plm_t *, plm_frame_t *f, void *user)
{
	ctx &c = *static_cast<ctx *>(user);
	SDL_UpdateYUVTexture(c.tex, nullptr, f->y.data, int(f->y.width), f->cb.data, int(f->cb.width), f->cr.data, int(f->cr.width));
	c.drawn = true;
}
void on_audio(plm_t *, plm_samples_t *s, void *user)
{
	ctx &c = *static_cast<ctx *>(user);
	if (c.audio) SDL_PutAudioStreamData(c.audio, s->interleaved, int(s->count * 2 * sizeof(float)));
}
}

bool play(SDL_Window *win, SDL_Renderer *ren, const std::string &path, float gain, const caption &label)
{
	plm_t *plm = plm_create_with_filename(path.c_str());
	if (!plm || !plm_probe(plm, 5000 * 1024) || !plm_get_num_video_streams(plm)) {
		fprintf(stderr, "intro: %s no es un vídeo MPEG-1 que se pueda leer (tools/intro.sh lo convierte)\n", path.c_str());
		if (plm) plm_destroy(plm);
		return false;
	}
	const int w = plm_get_width(plm), h = plm_get_height(plm);
	ctx c;
	c.tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_IYUV, SDL_TEXTUREACCESS_STREAMING, w, h);
	if (!c.tex) {
		fprintf(stderr, "intro: no hay textura: %s\n", SDL_GetError());
		plm_destroy(plm);
		return false;
	}
	SDL_SetTextureScaleMode(c.tex, SDL_SCALEMODE_LINEAR);
	if (plm_get_num_audio_streams(plm)) {
		SDL_AudioSpec spec{ SDL_AUDIO_F32, 2, plm_get_samplerate(plm) };
		c.audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
		if (c.audio) {
			SDL_SetAudioStreamGain(c.audio, gain);
			// (el sonido va un poco por delante: el que pide el dispositivo ya está en la cola)
			plm_set_audio_lead_time(plm, double(PLM_AUDIO_SAMPLES_PER_FRAME) / spec.freq * 2);
			SDL_ResumeAudioStreamDevice(c.audio);
		} else fprintf(stderr, "intro: sin sonido: %s\n", SDL_GetError());
	}
	plm_set_audio_enabled(plm, c.audio != nullptr);
	plm_set_video_decode_callback(plm, on_video, &c);
	plm_set_audio_decode_callback(plm, on_audio, &c);
	fprintf(stderr, "intro: %s, %dx%d, %.2f fps, %.1f s\n", path.c_str(), w, h, plm_get_framerate(plm), plm_get_duration(plm));

	// la imagen en 4:3 a toda la ventana (sin la presentación lógica del juego mientras tanto)
	int lw = 0, lh = 0;
	SDL_RendererLogicalPresentation mode;
	SDL_GetRenderLogicalPresentation(ren, &lw, &lh, &mode);
	SDL_SetRenderLogicalPresentation(ren, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
	const double shape = double(w) / h * plm_get_pixel_aspect_ratio(plm);

	SDL_Texture *cap = nullptr;
	if (!label.rgba.empty()) {
		cap = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, label.w, label.h);
		if (cap) {
			SDL_UpdateTexture(cap, nullptr, label.rgba.data(), label.w * 4);
			SDL_SetTextureScaleMode(cap, SDL_SCALEMODE_NEAREST);
			SDL_SetTextureBlendMode(cap, SDL_BLENDMODE_BLEND);
		}
	}
	std::vector<SDL_Event> others;   // (los del juego: a la cola otra vez al terminar)
	bool skip = false;
	Uint64 last = SDL_GetTicksNS(), decode_ns = 0, passes = 0;
	const Uint64 start = last;
	const char *shot = getenv("LB_INTRO_SHOT");
	while (!skip && !plm_has_ended(plm)) {
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			if ((e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
				e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_FINGER_DOWN) {
				skip = true;
				fprintf(stderr, "intro: evento 0x%x (tecla %d, botón %d)\n", e.type, e.type == SDL_EVENT_KEY_DOWN ? int(e.key.scancode) : -1,
						e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? int(e.gbutton.button) : -1);
			}
			else if (e.type == SDL_EVENT_KEY_UP || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP || e.type == SDL_EVENT_MOUSE_BUTTON_UP ||
					 e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION || e.type == SDL_EVENT_JOYSTICK_AXIS_MOTION ||
					 e.type == SDL_EVENT_FINGER_UP || e.type == SDL_EVENT_FINGER_MOTION) {
			}   // (sueltos y movimientos: no le sirven al juego después)
			else {
				if (e.type == SDL_EVENT_QUIT) skip = true;
				others.push_back(e);
			}
		}
		const Uint64 now = SDL_GetTicksNS();
		double dt = double(now - last) / 1e9;
		last = now;
		if (dt > 0.1) dt = 0.1;   // (una pausa larga, la ventana arrastrada: sin saltar)
		const Uint64 t0 = SDL_GetTicksNS();
		plm_decode(plm, dt);
		decode_ns += SDL_GetTicksNS() - t0;
		passes++;
		int ow = 0, oh = 0;
		SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
		SDL_FRect r{ 0, 0, float(ow), float(oh) };
		if (ow > oh * shape) { r.w = float(oh * shape); r.x = (ow - r.w) / 2; }
		else { r.h = float(ow / shape); r.y = (oh - r.h) / 2; }
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		if (c.drawn) SDL_RenderTexture(ren, c.tex, nullptr, &r);
		// START TO SKIP: abajo en el centro, al tamaño de la letra del arcade en esa imagen (16 de sus 384
		// líneas, en múltiplos enteros), parpadeando como su PRESS START (0,8 s encendido, 0,4 apagado)
		if (cap && fmod((now - start) / 1e9, 1.2) < 0.8) {
			const float k = std::max(1.0f, std::floor(r.h / 384.0f));
			SDL_FRect t{ 0, 0, label.w * k, label.h * k };
			t.x = std::floor(r.x + (r.w - t.w) / 2);
			t.y = std::floor(r.y + r.h - t.h - r.h * 0.04f);
			SDL_RenderTexture(ren, cap, nullptr, &t);
		}
		// (pruebas: LB_INTRO_SHOT=fichero.bmp guarda la imagen a los 15 s del vídeo)
		if (shot && plm_get_time(plm) >= 15.0) {
			if (SDL_Surface *sf = SDL_RenderReadPixels(ren, nullptr)) { SDL_SaveBMP(sf, shot); SDL_DestroySurface(sf); }
			shot = nullptr;
		}
		SDL_RenderPresent(ren);   // (con vsync espera al monitor; sin él, un respiro de medio fotograma)
		const Uint64 half = Uint64(5e8 / plm_get_framerate(plm));
		if (SDL_GetTicksNS() - now < half) SDL_DelayNS(half - (SDL_GetTicksNS() - now));
	}
	fprintf(stderr, "intro: %s a los %.1f s del vídeo (%.1f s reales, %llu pasos, decodificar %.2f ms por paso)\n", skip ? "saltada" : "terminada",
			plm_get_time(plm), (SDL_GetTicksNS() - start) / 1e9, (unsigned long long)passes, passes ? decode_ns / 1e6 / passes : 0.0);
	SDL_SetRenderLogicalPresentation(ren, lw, lh, mode);
	if (c.audio) SDL_DestroyAudioStream(c.audio);
	SDL_DestroyTexture(c.tex);
	if (cap) SDL_DestroyTexture(cap);
	plm_destroy(plm);
	for (SDL_Event &e : others) SDL_PushEvent(&e);
	(void)win;
	return true;
}

}
