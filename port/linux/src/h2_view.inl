/* Forerunner native Win64 development view of an MCC Halo 2 BSP.
 * No cache files or geometry owned by a second process. */
#include "../game/halo2/h2_view.h"

extern void platform_h2_look(int active, float *dx, float *dy);
extern void halo_mouse_angles(float x, float y, float *yaw, float *pitch);

static struct
{
	int requested, enabled, frames, textures, parts, ticks, scripted, held;
	Uint64 start;
	unsigned bytes, triangles, draws, first, copies, placed;
	float rows[4097][3][4];
	float camera[4], pitch;
	int lights[4097], pages;
	struct h2_target opponent;
	struct h2_view_rig *rig;
	int lateral, pose_start, posed_tick;
	unsigned posed;
	struct { unsigned char *bind; bgfx_dynamic_vertex_buffer_handle_t buffer; } skin[2048];
	struct h2_duel duel;
	float hurt;
	int defeated, round_start, round_end, match;
	unsigned wins, losses;
	struct h2_target initial_target;
	struct h2_weapon_spawn initial_items[256];
	float initial_camera[4];
	bgfx_uniform_handle_t score, scale, blend, primary, ambient, sun, incident, specular;
	unsigned decoded;
	unsigned opponent_row, opponent_parts, opponent_active;
	unsigned lit, weapon_first, weapon_count, equipped;
	int use_held, drop_held;
	float impact[4], kick;
	bgfx_uniform_handle_t contact;
	unsigned char visible[256];
	struct h2_weapon_spawn weapons[256];
	struct { long id; bgfx_texture_handle_t handle; } texture[1280];
	struct { int slot, light, dome, detail, secondary; int bump; float scale[4], blend[4], primary[4], specular[4]; unsigned count, first, copies; bgfx_vertex_buffer_handle_t buffer; } part[2048];
	bgfx_vertex_layout_t layout;
	bgfx_uniform_handle_t eye, facing, row[3], lighting;
	struct bg_shader *vs, *fs;
} h2v;

static int bg_h2_light(long id)
{
	for (int i=0; i<h2v.textures; i++) if (h2v.texture[i].id==id) return i;
	return -1;
}

static int bg_h2_placements(const struct h2_placement *items, unsigned count)
{
	if (count>4097-h2v.placed) return 0;
	h2v.first = h2v.placed;
	h2v.copies = count;
	for (unsigned i=0; i<count; i++)
	{
		h2v.lights[h2v.placed] = bg_h2_light(items[i].light);
		float (*rows)[4] = h2v.rows[h2v.placed++];
		for (int j=0; j<3; j++)
		{
			for (int k=0; k<3; k++) rows[j][k] = items[i].scale*items[i].axis[k][j];
			rows[j][3] = items[i].translation[j];
		}
	}
	return 1;
}

static int bg_h2_replacement(struct h2_view_rig *rig,const struct h2_view_sink *sink)
{
	int parts=h2v.parts, textures=h2v.textures;
	unsigned bytes=h2v.bytes, triangles=h2v.triangles, decoded=h2v.decoded, draws=h2v.draws, opponents=h2v.opponent_parts;
	if (h2_view_rig_submit(rig,sink)) return 1;
	while (h2v.parts>parts)
	{
		int p=--h2v.parts;
		bgfx_destroy_dynamic_vertex_buffer(h2v.skin[p].buffer);
		SDL_free(h2v.skin[p].bind);
		h2v.skin[p].bind=NULL;
	}
	while (h2v.textures>textures)
		bgfx_destroy_texture(h2v.texture[--h2v.textures].handle);
	h2v.decoded=decoded;
	h2v.bytes=bytes;
	h2v.triangles=triangles;
	h2v.draws=draws;
	h2v.opponent_parts=opponents;
	return 0;
}

static int bg_h2_target(const struct h2_target *target, struct h2_view_rig *rig)
{
	struct h2_placement item={0};
	item.axis[0][0]=item.axis[1][1]=cosf(target->yaw);
	item.axis[0][1]=sinf(target->yaw);
	item.axis[1][0]=-item.axis[0][1];
	item.axis[2][2]=item.scale=1;
	item.light=-1;
	memcpy(item.translation,target->position,12);
	if (!bg_h2_placements(&item,1)) return 0;
	h2v.duel.player=h2v.opponent=*target;
	h2v.opponent_row=h2v.first;
	h2v.rig=rig;
	return 1;
}

static int bg_h2_weapons(const struct h2_weapon_spawn *items, unsigned count, const char *name)
{
	if (!count || count>256-h2v.weapon_count || count>4097-h2v.placed) return 0;
	if (!h2v.weapon_count) h2v.weapon_first=h2v.placed;
	h2v.first=h2v.placed;
	h2v.copies=count;
	for (unsigned n=0; n<count; n++)
	{
		const float *r=items[n].rotation;
		float cy=cosf(r[0]), sy=sinf(r[0]), cp=cosf(r[1]), sp=sinf(r[1]), cr=cosf(r[2]), sr=sinf(r[2]);
		const float *v=items[n].position;
		float rows[3][4]={{cy*cp,cy*sp*sr-sy*cr,cy*sp*cr+sy*sr,v[0]},
			{sy*cp,sy*sp*sr+cy*cr,sy*sp*cr-cy*sr,v[1]}, {-sp,cp*sr,cp*cr,v[2]}};
		memcpy(h2v.rows[h2v.placed++],rows,sizeof(rows));
		h2v.weapons[h2v.weapon_count++]=items[n];
		if (h2v.scripted)
			platform_log("H2 item: %ld %s %.3f %.3f %.3f",items[n].scenario_index,name,v[0],v[1],v[2]);
	}
	return 1;
}

static int bg_h2_texture(long id, unsigned w, unsigned h, const unsigned char *pixels)
{
	unsigned bytes = w*h*4;
	if (h2v.textures >= 1280 || bytes > 128*1024*1024-h2v.bytes) return 0;
	bgfx_texture_handle_t tex = bgfx_create_texture_2d(w,h,false,1,BGFX_TEXTURE_FORMAT_BGRA8,
		BGFX_SAMPLER_MIN_ANISOTROPIC | BGFX_SAMPLER_MAG_ANISOTROPIC,bgfx_copy(pixels,bytes),0);
	if (!BGFX_HANDLE_IS_VALID(tex)) return 0;
	if (id < -1) h2v.pages++;
	h2v.texture[h2v.textures].id = id;
	h2v.texture[h2v.textures++].handle = tex;
	h2v.bytes += bytes;
	return 1;
}

static int bg_h2_triangles(long id, unsigned triangles, const unsigned char *indices,
	const unsigned char *xyz, const unsigned char *uv, const unsigned char *light_uv, long light, const float *bounds, unsigned stride, const struct h2_view_material *material, const struct h2_view_skin *skin)
{
	int slot;
	for (slot=0; slot<h2v.textures && h2v.texture[slot].id!=id; slot++) {}
	if (bounds)
	{
		if (!h2v.weapon_count && !h2v.opponent_row) { h2v.first=0; h2v.copies=1; }
		light_uv=NULL;
	}
	unsigned count = triangles*3, bytes = count*32;
	if (h2v.copies>2048-h2v.draws || slot==h2v.textures || h2v.parts>=2048 || bytes>128*1024*1024-h2v.bytes) return 0;
	int skinned=h2v.rig && h2v.opponent_row && (stride>=16 || stride==12);
	unsigned char *bind=NULL;
	if (skinned)
	{
		if (count>(128*1024*1024-h2v.bytes-bytes)/40) return 0;
		bind=SDL_malloc(count*40);
		if (!bind) return 0;
	}
	const bgfx_memory_t *mem = bgfx_alloc(bytes);
	if (!mem) { SDL_free(bind); return 0; }
	memset(mem->data,0,bytes);
	for (unsigned i=0; i<count; i++)
	{
		unsigned v = indices[2*i] | ((unsigned)indices[2*i+1]<<8);
		memcpy(mem->data+32*i,xyz+v*stride,12);
		memcpy(mem->data+32*i+16,uv+v*8,8);
		if (bounds)
		{
			float *vertex=(float *)(mem->data+32*i);
			for (unsigned k=0; k<5; k++)
			{
				unsigned at=k<3 ? k : k+1;
				vertex[at]=bounds[2*k]+0.5f*(vertex[at]+1.f)*(bounds[2*k+1]-bounds[2*k]);
			}
		}
		if (light_uv) memcpy(mem->data+32*i+24,light_uv+v*8,8);
		if (bind)
		{
			/* h2_biped.c section node remap. Retain all four PC weights. */
			unsigned char *dst=bind+40*i;
			const unsigned char *src=xyz+v*stride+12;
			memcpy(dst,mem->data+32*i,32);
			if (stride==12)
			{
				memset(dst+32,0,8);
				dst[32]=skin->rigid>=0 && skin->rigid<64 ? skin->rigid : 0;
				dst[36]=255;
				continue;
			}
			for (int k=0;k<4;k++)
			{
				dst[32+k]=skin->map && src[k]<skin->size ? skin->map[src[k]] : src[k];
				dst[36+k]=stride==16 ? (k==0 ? 255 : 0) : src[4+k];
			}
		}
	}
	bgfx_vertex_buffer_handle_t buffer=BGFX_INVALID_HANDLE;
	if (bind)
	{
		bgfx_dynamic_vertex_buffer_handle_t dynamic=bgfx_create_dynamic_vertex_buffer_mem(mem,&h2v.layout,BGFX_BUFFER_NONE);
		if (!BGFX_HANDLE_IS_VALID(dynamic)) { SDL_free(bind); return 0; }
		h2v.skin[h2v.parts].bind=bind;
		h2v.skin[h2v.parts].buffer=dynamic;
		h2v.bytes+=count*40;
	}
	else
	{
		buffer=bgfx_create_vertex_buffer(mem,&h2v.layout,0);
		if (!BGFX_HANDLE_IS_VALID(buffer)) return 0;
	}
	h2v.part[h2v.parts].dome = bounds!=NULL && !h2v.weapon_count && !h2v.opponent_row;
	h2v.part[h2v.parts].first = h2v.first;
	h2v.part[h2v.parts].copies = h2v.copies;
	h2v.part[h2v.parts].slot = slot;
	int p=h2v.parts;
	h2v.part[p].detail=material ? material->detail_tag : -1;
	h2v.part[p].primary[3]=material ? material->masked : 0;
	h2v.part[p].bump=material && material->masked ? bg_h2_light(material->bump_tag) : -1;
	if (material) memcpy(h2v.part[p].specular,material->specular,sizeof(material->specular));
	if (material && material->masked) memcpy(h2v.part[p].primary,material->primary,3*sizeof(float));
	h2v.part[p].secondary=material && (material->blended || material->masked) ? material->secondary_tag : -1;
	if (material) ++h2v.decoded;
	for (int a=0;a<2;a++)
	{
		h2v.part[p].scale[a]=material ? material->base_scale[a] : 1;
		h2v.part[p].scale[2+a]=material ? material->detail_scale[a] : 1;
		h2v.part[p].blend[a]=material ? material->secondary_scale[a] : 1;
		if (material && material->masked) h2v.part[p].blend[a]=material->bump_scale[a];
	}
	int chart = !light_uv ? -1 : h2v.first ? -2 : bg_h2_light(light);
	h2v.part[h2v.parts].light = chart;
	for (unsigned j=0; j<h2v.copies; j++)
		if ((chart==-2 ? h2v.lights[h2v.first+j] : chart)>=0) h2v.lit += triangles;
	h2v.part[h2v.parts].count = count;
	h2v.part[h2v.parts++].buffer = buffer;
	h2v.bytes += bytes;
	if (h2v.opponent_row) h2v.opponent_parts++;
	else if (h2v.weapon_count)
		memset(h2v.visible+h2v.first-h2v.weapon_first,1,h2v.copies);
	h2v.draws += h2v.copies;
	h2v.triangles += triangles*h2v.copies;
	return 1;
}

static void bg_h2_held_rows(float rows[3][4])
{
	float c=cosf(h2v.camera[3]), s=sinf(h2v.camera[3]), cp=cosf(h2v.pitch), sp=sinf(h2v.pitch);
	const struct h2_weapon_spawn *w=&h2v.weapons[h2v.equipped-1];
	float dip=w->reload_ticks ? sinf(3.14159265f*w->reload_ticks/ceilf(30.f*w->reload_seconds)) : 0;
	float basis[3][3]={{c*cp,-s,-c*sp},{s*cp,c,-s*sp},{sp,0,cp}};
	for (int k=0; k<3; k++)
	{
		memcpy(rows[k],basis[k],12);
		rows[k][3]=h2v.camera[k]+(.21f-.018f*h2v.kick)*basis[k][0]-.095f*basis[k][1]-(.09f+.09f*dip)*basis[k][2];
	}
}

static void bg_h2_next_round(void)
{
	h2_view_restart();
	memcpy(h2v.camera,h2v.initial_camera,sizeof(h2v.camera));
	memset(&h2v.duel,0,sizeof(h2v.duel));
	h2v.duel.player=h2v.opponent=h2v.initial_target;
	h2v.opponent_active=h2v.equipped=0;
	for (unsigned i=0;i<h2v.weapon_count;i++)
	{
		h2v.weapons[i]=h2v.initial_items[i];
		for (int k=0;k<3;k++)
			h2v.rows[h2v.weapon_first+i][k][3]=h2v.weapons[i].position[k];
	}
	h2v.pitch=h2v.hurt=h2v.kick=h2v.impact[3]=0;
	h2v.pose_start=h2v.round_start=h2v.ticks;
	h2v.round_end=0;
}

static void bg_h2_finish(void)
{
	platform_h2_look(0,NULL,NULL);
	h2_view_leave();
	for (int i=0; i<3; i++) if (BGFX_HANDLE_IS_VALID(h2v.row[i])) bgfx_destroy_uniform(h2v.row[i]);
	h2_view_rig_free(h2v.rig);
	h2v.rig=NULL;
	while (h2v.parts)
	{
		int p=--h2v.parts;
		if (h2v.skin[p].bind)
		{
			bgfx_destroy_dynamic_vertex_buffer(h2v.skin[p].buffer);
			SDL_free(h2v.skin[p].bind);
		}
		else bgfx_destroy_vertex_buffer(h2v.part[p].buffer);
	}
	while (h2v.textures) bgfx_destroy_texture(h2v.texture[--h2v.textures].handle);
	if (BGFX_HANDLE_IS_VALID(h2v.ambient)) bgfx_destroy_uniform(h2v.ambient);
	if (BGFX_HANDLE_IS_VALID(h2v.sun)) bgfx_destroy_uniform(h2v.sun);
	if (BGFX_HANDLE_IS_VALID(h2v.incident)) bgfx_destroy_uniform(h2v.incident);
	if (BGFX_HANDLE_IS_VALID(h2v.specular)) bgfx_destroy_uniform(h2v.specular);
	if (BGFX_HANDLE_IS_VALID(h2v.primary)) bgfx_destroy_uniform(h2v.primary);
	if (BGFX_HANDLE_IS_VALID(h2v.scale)) bgfx_destroy_uniform(h2v.scale);
	if (BGFX_HANDLE_IS_VALID(h2v.blend)) bgfx_destroy_uniform(h2v.blend);
	if (BGFX_HANDLE_IS_VALID(h2v.score)) bgfx_destroy_uniform(h2v.score);
	if (BGFX_HANDLE_IS_VALID(h2v.contact)) bgfx_destroy_uniform(h2v.contact);
	if (BGFX_HANDLE_IS_VALID(h2v.lighting)) bgfx_destroy_uniform(h2v.lighting);
	if (BGFX_HANDLE_IS_VALID(h2v.eye)) bgfx_destroy_uniform(h2v.eye);
	if (BGFX_HANDLE_IS_VALID(h2v.facing)) bgfx_destroy_uniform(h2v.facing);
	h2v.enabled = -1;
}

/* Called by the Win64 game selector before control returns to the game.
 * A launcher frame may already have disabled the environment-only path. */
int bg_h2_request_practice(void)
{
	if (!bg_vulkan || h2v.start || h2v.parts || h2v.textures) return 0;
	h2v.requested=1;
	h2v.enabled=0;
	return 1;
}

static void bg_h2_view(void)
{
	static const struct h2_view_sink sink = {bg_h2_replacement,bg_h2_target,bg_h2_weapons,bg_h2_placements,bg_h2_texture,bg_h2_triangles};
	static const char vertex[] =
		"layout(location = 0) in vec4 a_position;\n"
		"layout(location = 1) in vec4 a_normal;\n"
		"uniform vec4 h2_x;\nuniform vec4 h2_y;\nuniform vec4 h2_z;\n"
		"uniform vec4 h2_eye;\nuniform vec4 h2_facing;\nout vec4 xT0;\nout vec4 xT1;\n"
		"void main()\n{\n"
		"vec4 q=vec4(a_position.xyz,1.0);\n"
		"vec3 p=vec3(dot(h2_x,q),dot(h2_y,q),dot(h2_z,q))-h2_eye.xyz*(1.0-h2_facing.w);\n"
		"float forwardZ=dot(p.xy,h2_facing.xy);\n"
		"float z=forwardZ*cos(h2_eye.w)+p.z*sin(h2_eye.w);\n"
		"float upZ=p.z*cos(h2_eye.w)-forwardZ*sin(h2_eye.w);\n"
		"gl_Position=vec4(dot(p.xy,vec2(h2_facing.y,-h2_facing.x)),upZ*h2_facing.z,mix(z-0.02,z*0.999999,h2_facing.w),z);\n"
		"xT0=a_normal; xT1=vec4(p+h2_eye.xyz,1.0-h2_facing.w);\n}\n";
	/* BirchWoodGod, ChupathingyCE/chupathingyce #3017,
	 * f8265a563fad02f6bc78d92fd7433265883630d0, h2_lighting.c PC H2 tier.
	 * The full-resolution MCC texel holds half the light. Double the
	 * product in the material pass, preserving highlights on dark albedo. */
	static const char fragment[] =
		"in vec4 xT0;\nin vec4 xT1;\nuniform vec4 h2_contact;\nuniform sampler2D tex0;\nuniform sampler2D tex1;\n"
		"uniform sampler2D tex2;\nuniform sampler2D tex3;\nuniform vec4 h2_ambient;\nuniform vec4 h2_sun;\nuniform vec4 h2_incident;\nuniform vec4 h2_specular;\nuniform vec4 h2_eye;\nuniform vec4 h2_primary;\nuniform vec4 h2_scale;\nuniform vec4 h2_blend;\nuniform vec4 h2_score;\nuniform vec4 h2_light;\nlayout(location = 0) out vec4 fragment_color;\n"
		"void main()\n{\n"
		"vec4 base=texture(tex0,xT0.xy*h2_scale.xy);\n"
		"vec3 diffuse=base.rgb;\n"
		"if(h2_blend.z>0.0) {\n"
		"vec3 detail=texture(tex2,xT0.xy*h2_scale.zw).rgb;\n"
		"if(h2_blend.w>0.0) detail=mix(detail,texture(tex3,xT0.xy*h2_blend.xy).rgb,base.a);\n"
		"diffuse*=2.0*detail;\n}\n"
		/* h3_obj8.inc two_change_color, primary channel as packed by
		 * h3_spartan.c. No secondary override for this opponent. */
		"if(h2_primary.w==1.0) diffuse*=mix(vec3(1.0),h2_primary.rgb,texture(tex3,xT0.xy).b);\n"
		/* ChupathingyCE h3_obj8.inc, derivative tangent frame and Phong lobe.
		 * The bump has already been converted from the source normal format. */
		"if(h2_primary.w>0.0 && h2_ambient.w>0.0) {\n"
		"vec3 v=normalize(h2_eye.xyz-xT1.xyz);\n"
		"vec3 dp1=dFdx(xT1.xyz),dp2=dFdy(xT1.xyz);\n"
		"vec3 n=normalize(cross(dp1,dp2)); if(dot(n,v)<0.0) n=-n;\n"
		"if(h2_sun.w>0.0){\n"
		"vec2 buv=xT0.xy*h2_blend.xy;vec2 e1=dFdx(buv),e2=dFdy(buv);\n"
		"vec3 p2=cross(dp2,n),p1=cross(n,dp1);\n"
		"vec3 t=p2*e1.x+p1*e2.x,b=p2*e1.y+p1*e2.y;\n"
		"float scale=inversesqrt(max(max(dot(t,t),dot(b,b)),1e-20));\n"
		"vec2 s=texture(tex1,buv).rg*2.0-1.0;float bz=sqrt(max(1.0-dot(s,s),0.0));\n"
		"n=normalize(t*scale*s.x+b*scale*s.y+n*max(bz,0.05));}\n"
		"float nl=max(dot(n,h2_incident.xyz),0.0);\n"
		"float nh=max(dot(n,normalize(h2_incident.xyz+v)),0.0);\n"
		"float lobe=pow(nh,max(1.0,h2_specular.w))*nl;\n"
		"diffuse=diffuse*(h2_ambient.rgb+h2_sun.rgb*nl)+h2_sun.rgb*h2_specular.rgb*lobe*texture(tex3,xT0.xy).r;}\n"
		"vec3 light=texture(tex1,xT0.zw).rgb*2.0;\n"
		"float flash=h2_contact.w*xT1.w*(1.0-smoothstep(0.0,0.05,distance(xT1.xyz,h2_contact.xyz)));\n"
		"fragment_color=vec4(diffuse*mix(vec3(1.0),light,h2_light.w)+vec3(flash),1.0);\n"
		"vec2 edge=gl_FragCoord.xy*h2_light.yz*2.0-1.0;\n"
		"fragment_color.rgb=mix(fragment_color.rgb,vec3(0.65,0.01,0.01),h2_light.x*smoothstep(0.35,1.25,length(edge)));\n"
		"if (h2_score.z>0.0 && abs(edge.y+0.88)<0.013) {\n"
		"float x=abs(edge.x); float n=edge.x<0.0?h2_score.x:h2_score.y;\n"
		"if(abs(x-0.04)<0.02 || abs(x-0.09)<0.02) fragment_color.rgb=n>floor(x*16.0)?(edge.x<0.0?vec3(0.1,0.7,1.0):vec3(1.0,0.2,0.1)):vec3(0.12);\n}\n}\n";
	if (h2v.enabled < 0) return;
	if (!h2v.enabled)
	{
		const char *name = h2v.requested ? "lockout" : getenv("FORERUNNER_H2_VIEW");
		h2v.enabled = -1;
		if (!name || !*name || !bg_vulkan) return;
		h2v.row[0] = bgfx_create_uniform("h2_x",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.row[1] = bgfx_create_uniform("h2_y",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.row[2] = bgfx_create_uniform("h2_z",BGFX_UNIFORM_TYPE_VEC4,1);
		const char *route=getenv("FORERUNNER_H2_WALK_CHECK");
		int series=route && !strcmp(route,"match");
		h2v.scripted = series ? 5 : route && !strcmp(route,"defeat") ? 4 : route && !strcmp(route,"combat") ? 3 : route && !strcmp(route,"burst") ? 2 : route && !strcmp(route,"1");
		h2v.placed = h2v.copies = 1;
		for (int k=0; k<3; k++) h2v.rows[0][k][k] = 1;
		h2v.ambient = bgfx_create_uniform("h2_ambient",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.sun = bgfx_create_uniform("h2_sun",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.incident = bgfx_create_uniform("h2_incident",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.specular = bgfx_create_uniform("h2_specular",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.primary = bgfx_create_uniform("h2_primary",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.scale = bgfx_create_uniform("h2_scale",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.blend = bgfx_create_uniform("h2_blend",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.score = bgfx_create_uniform("h2_score",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.contact = bgfx_create_uniform("h2_contact",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.lighting = bgfx_create_uniform("h2_light",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.eye = bgfx_create_uniform("h2_eye",BGFX_UNIFORM_TYPE_VEC4,1);
		h2v.facing = bgfx_create_uniform("h2_facing",BGFX_UNIFORM_TYPE_VEC4,1);
		bgfx_vertex_layout_begin(&h2v.layout,BGFX_RENDERER_TYPE_NOOP);
		bgfx_vertex_layout_add(&h2v.layout,BGFX_ATTRIB_POSITION,4,BGFX_ATTRIB_TYPE_FLOAT,false,false);
		bgfx_vertex_layout_add(&h2v.layout,BGFX_ATTRIB_NORMAL,4,BGFX_ATTRIB_TYPE_FLOAT,false,false);
		bgfx_vertex_layout_end(&h2v.layout);
		if (!BGFX_HANDLE_IS_VALID(h2v.ambient) || !BGFX_HANDLE_IS_VALID(h2v.sun) ||
			!BGFX_HANDLE_IS_VALID(h2v.incident) || !BGFX_HANDLE_IS_VALID(h2v.specular) ||
			!BGFX_HANDLE_IS_VALID(h2v.primary) || !BGFX_HANDLE_IS_VALID(h2v.scale) || !BGFX_HANDLE_IS_VALID(h2v.blend) || !BGFX_HANDLE_IS_VALID(h2v.score) || !BGFX_HANDLE_IS_VALID(h2v.contact) || !BGFX_HANDLE_IS_VALID(h2v.lighting) || !BGFX_HANDLE_IS_VALID(h2v.eye) || !BGFX_HANDLE_IS_VALID(h2v.facing) ||
			!BGFX_HANDLE_IS_VALID(h2v.row[0]) || !BGFX_HANDLE_IS_VALID(h2v.row[1]) ||
			!BGFX_HANDLE_IS_VALID(h2v.row[2]) || !h2_view_load(name,h2v.requested,h2v.camera,&sink) || !h2v.parts ||
			(h2v.requested && (!h2v.opponent_parts || !h2v.weapon_count)))
		{
			platform_log("H2 view: load failed after %d parts",h2v.parts);
			bg_h2_finish();
			return;
		}
		unsigned detailed=0, blended=0, bumped=0, glossy=0;
		for (int p=0;p<h2v.parts;p++)
		{
			int d=bg_h2_light(h2v.part[p].detail), b=bg_h2_light(h2v.part[p].secondary);
			h2v.part[p].blend[2]=d>=0;
			h2v.part[p].blend[3]=d>=0 && b>=0 && !h2v.part[p].primary[3];
			detailed+=d>=0;
			bumped+=h2v.part[p].bump>=0;
			glossy+=h2v.part[p].primary[3]>0 && h2v.part[p].specular[3]>0;
			blended+=h2v.part[p].blend[3]>0;
			h2v.part[p].detail=d>=0 ? d : h2v.part[p].slot;
			h2v.part[p].secondary=b>=0 ? b : h2v.part[p].slot;
		}
		if (bumped)
			platform_log("H3 surfaces: %u normal mapped, %u specular, direct %.3f %.3f %.3f",bumped,glossy,
				h2v.opponent.prt[4],h2v.opponent.prt[5],h2v.opponent.prt[6]);
		platform_log("H2 materials: %u decoded %u detailed %u blended",h2v.decoded,detailed,blended);
		h2v.match=h2v.opponent_row && (!h2v.scripted || series);
		if (h2v.match)
		{
			memcpy(h2v.initial_camera,h2v.camera,sizeof(h2v.camera));
			memcpy(h2v.initial_items,h2v.weapons,h2v.weapon_count*sizeof(*h2v.weapons));
			h2v.initial_target=h2v.opponent;
		}
		h2v.vs = bg_shader_get(vertex,FALSE,0,"H2 native world",TRUE);
		h2v.fs = bg_shader_get(fragment,TRUE,0,"H2 native lightmaps",TRUE);
		h2v.enabled = 1;
		platform_log("H2 view: %d lightmap pages, %u charted triangles",h2v.pages,h2v.lit);
		platform_log("H2 view: %s %d parts %u triangles %d textures %u bytes %u placements",name,h2v.parts,h2v.triangles,h2v.textures,h2v.bytes,h2v.placed-1-h2v.weapon_count-(h2v.opponent_row!=0));
	}
	if (++h2v.frames>360 && !h2v.start) { bg_h2_finish(); return; }
	if (!bg_shader_ready(h2v.vs) || !bg_shader_ready(h2v.fs)) return;
	bgfx_program_handle_t program = bg_program_get(h2v.vs,h2v.fs);
	struct bg_target *target = bg_target_get(&device.back_buffer);
	struct bg_target *depth = bg_target_get(device.depth_stencil);
	if (!BGFX_HANDLE_IS_VALID(program) || !target || !depth || !depth->depth ||
		depth->pixel_width!=target->pixel_width || depth->pixel_height!=target->pixel_height ||
		!target->pixel_height || depth->samples!=target->samples || bg.view+3>=BG_MAXIMUM_VIEWS) return;
	bgfx_frame_buffer_handle_t framebuffer = bg_framebuffer_get(target,depth);
	if (!BGFX_HANDLE_IS_VALID(framebuffer)) return;
	unsigned short rect[4] = {0,0,(unsigned short)target->pixel_width,(unsigned short)target->pixel_height};
	if (!h2v.start) h2v.start = SDL_GetTicksNS();
	Uint64 elapsed = SDL_GetTicksNS()-h2v.start;
	const bool *keys = SDL_GetKeyboardState(NULL);
	if (elapsed>(h2v.match ? (h2v.scripted ? 52000000000ULL : 300000000000ULL) : h2v.scripted>=3 ? 15500000000ULL : h2v.scripted ? 9400000000ULL : 60000000000ULL) || keys[SDL_SCANCODE_F10]) { bg_h2_finish(); return; }
	int due = (int)(elapsed*30/1000000000ULL);
	if (due-h2v.ticks>8) due = h2v.ticks+8;
	int capture_tick = 0;
	if (!h2v.scripted)
	{
		float dx,dy,yaw_delta,pitch_delta;
		platform_h2_look(1,&dx,&dy);
		halo_mouse_angles(dx,dy,&yaw_delta,&pitch_delta);
		h2v.camera[3] += yaw_delta;
		h2v.pitch += pitch_delta;
	}
	while (h2v.ticks < due)
	{
		++h2v.ticks;
		if (h2v.round_end)
		{
			if (h2v.ticks-h2v.round_end<60) continue;
			if (h2v.wins==2 || h2v.losses==2)
			{
				platform_log("H2 match complete: %u-%u",h2v.wins,h2v.losses);
				bg_h2_finish();
				return;
			}
			bg_h2_next_round();
			continue;
		}
		int t=h2v.ticks-h2v.round_start;
		if (h2v.defeated)
		{
			if (t-h2v.defeated>=30) { bg_h2_finish(); return; }
			continue;
		}
		float f = keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S];
		float r = keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A];
		int jump = keys[SDL_SCANCODE_SPACE] && !h2v.held;
		h2v.held = keys[SDL_SCANCODE_SPACE];
		if (h2v.scripted>=2)
		{
			if (!h2v.weapon_count) { bg_h2_finish(); return; }
			struct h2_weapon_spawn *item=&h2v.weapons[0];
			float dx=item->position[0]-h2v.camera[0], dy=item->position[1]-h2v.camera[1];
			h2v.camera[3]=atan2f(dy,dx);
			h2v.pitch=-.85f;
			if (h2v.scripted>=3 && t>=104)
			{
				const float *aim=t>=120 && t<200 ? h2v.opponent.home : h2v.opponent.position;
				float tx=aim[0]-h2v.camera[0], ty=aim[1]-h2v.camera[1];
				h2v.camera[3]=atan2f(ty,tx);
				h2v.pitch=atan2f(aim[2]+.36f-h2v.camera[2],sqrtf(tx*tx+ty*ty));
				if (t==104) capture_tick=t;
			}
			if (h2v.scripted>=3 && t==1)
				platform_log("H2 target: %u parts body %.3f shield %.3f delay %.2f recharge %.2f bullet %.3f armor %.3f %.3f",
					h2v.opponent_parts,h2v.opponent.body,h2v.opponent.shield,h2v.opponent.delay,h2v.opponent.recharge,item->shot.damage,item->shot.shield_scale,item->shot.body_scale);
			jump=0;
			r=0;
			f=t<100 && dx*dx+dy*dy>.09f;
			if (t==1) platform_log("H2 burst: start %.3f %.3f %.3f capacity %u rate %.2f shots %u recovery %.3f latch %u",
				h2v.camera[0],h2v.camera[1],h2v.camera[2],item->capacity,item->rate,item->burst,item->recovery,item->latched);
		}
		else if (h2v.scripted)
		{
			f = (t>65 && t<=85) || (t>86 && t<=150);
			r = (t>86 && t<=150) ? .36f : 0;
			jump = t==15;
			if (t>123)
			{
				f=-.45f;
				r=-1.f;
				if (t>=145)
				{
					h2v.camera[3]=-1.76f;
					f=t<=158 ? 1 : 0;
					r=0;
				}
				h2v.pitch=-.72f;
			}
			if (t==3 || t==7 || t==11)
			{
				float yaw_delta,pitch_delta;
				halo_mouse_angles(0,t==7 ? 400.f : -200.f,&yaw_delta,&pitch_delta);
				h2v.pitch += pitch_delta;
				capture_tick = t;
				platform_log("H2 view: look %d pitch %.4f",t,h2v.pitch);
			}
		}
		else
		{
			h2v.camera[3] += (keys[SDL_SCANCODE_LEFT]-keys[SDL_SCANCODE_RIGHT])*.05f;
			h2v.pitch += (keys[SDL_SCANCODE_UP]-keys[SDL_SCANCODE_DOWN])*.05f;
		}
		float step = f && r ? .05f/sqrtf(f*f+r*r) : .05f;
		int state = h2_view_step(h2v.camera,f*step,r*step,jump);
		if (!state) { platform_log("H2 view: invalid contacts at tick %d",t); bg_h2_finish(); return; }
		int take=h2v.scripted>=2 ? t==101 : h2v.scripted ? t==12 || t==164 || t==181 || t==251 : keys[SDL_SCANCODE_E];
		int drop=h2v.scripted>=2 ? 0 : h2v.scripted ? t==172 || t==245 : keys[SDL_SCANCODE_G];
		unsigned previous=h2v.equipped;
		h2v.equipped=h2_view_use(h2v.weapons,h2v.visible,h2v.weapon_count,
			take && !h2v.use_held,drop && !h2v.drop_held);
		if (previous!=h2v.equipped)
		{
			if (previous)
			{
				struct h2_weapon_spawn *old=&h2v.weapons[previous-1];
				for (int j=0; j<3; j++)
					h2v.rows[h2v.weapon_first+previous-1][j][3]=old->position[j];
				if (h2v.scripted) platform_log("H2 drop: tick %d row %ld",t,old->scenario_index);
			}
			if (h2v.scripted && h2v.equipped)
			{
				struct h2_weapon_spawn *held=&h2v.weapons[h2v.equipped-1];
				platform_log("H2 pickup: tick %d row %ld definition %ld",t,held->scenario_index,held->definition);
			}
		}
		struct h2_fire_events events;
		int trigger=(h2v.scripted==4 || (h2v.scripted==5 && h2v.wins+h2v.losses==1)) ? 0 : h2v.scripted>=3 ? t==110 || t==138 || (t>=300 && t<=435 && (t-300)%15==0) : h2v.scripted>=2 ? t==110 || (t>=140 && t<190) || t==201 : h2v.scripted ? (t>=188 && t<207) || t==218 || t==258 :
			(SDL_GetMouseState(NULL,NULL)&SDL_BUTTON_LMASK)!=0 && SDL_GetKeyboardFocus()!=NULL;
		int reload=h2v.scripted>=3 ? 0 : h2v.scripted>=2 ? t==111 || t==212 || t==218 : h2v.scripted ? t==209 : keys[SDL_SCANCODE_R];
		h2v.pitch=fminf(1.55f,fmaxf(-1.55f,h2v.pitch));
		if (h2v.opponent_parts && !h2v.opponent_active && h2v.equipped)
		{
			float dx=h2v.camera[0]-h2v.opponent.position[0], dy=h2v.camera[1]-h2v.opponent.position[1];
			if (dx*dx+dy*dy>1.f) h2v.opponent_active=1;
		}
		if (h2v.opponent_active && h2v.opponent.body>0)
		{
			float step=h2v.scripted && (t<120 || t>=365) ? 0 : .025f;
			if (!h2_view_strafe(&h2v.opponent,step))
			{
				platform_log("H2 view: invalid target contacts at tick %d",t);
				bg_h2_finish();
				return;
			}
			int lateral=step ? h2v.opponent.direction : 0;
			if (h2v.lateral!=lateral)
			{
				h2v.lateral=lateral;
				h2v.pose_start=h2v.ticks;
			}
			float (*rows)[4]=h2v.rows[h2v.opponent_row];
			rows[0][0]=rows[1][1]=cosf(h2v.opponent.yaw);
			rows[1][0]=sinf(h2v.opponent.yaw);
			rows[0][1]=-rows[1][0];
			for (int axis=0; axis<3; axis++) rows[axis][3]=h2v.opponent.position[axis];
			if (h2v.scripted && (t==120 || t==137 || t==142 || t==300 || t==330 || t==380))
			{
				platform_log("H2 strafe: tick %d xyz %.4f %.4f %.4f",t,rows[0][3],rows[1][3],rows[2][3]);
				capture_tick=t;
			}
		}
		h2_view_fire(&h2v.duel,h2v.opponent_active ? &h2v.opponent : NULL,h2v.weapons,h2v.camera[3],h2v.pitch,trigger,reload,&events);
		h2v.hurt=events.hit_player ? .55f : fmaxf(0,h2v.hurt-.07f);
		if (h2v.scripted && (events.incoming || events.hit_player))
			platform_log("H2 duel: tick %d fired %u hit %u loaded %u shield %.3f body %.3f",t,
				events.incoming,events.hit_player,h2v.duel.rifle.loaded,h2v.duel.player.shield,h2v.duel.player.body);
		if (h2v.match && h2v.duel.active && (h2v.duel.player.body<=0 || h2v.opponent.body<=0))
		{
			if (h2v.duel.player.body>0) ++h2v.wins;
			else if (h2v.opponent.body>0) ++h2v.losses;
			h2v.round_end=h2v.ticks;
			h2v.hurt=h2v.duel.player.body<=0 ? 1 : 0;
			platform_log("H2 round: %u-%u tick %d",h2v.wins,h2v.losses,t);
			if (h2v.scripted) capture_tick=h2v.ticks;
			break;
		}
		if (h2v.duel.active && h2v.duel.player.body<=0)
		{
			h2v.defeated=t;
			h2v.hurt=1;
			platform_log("H2 defeat: tick %d",t);
			break;
		}
		if (h2v.scripted>=3 && (t==264 || t==272 || t==299 || t==429))
		{
			platform_log("H2 recovery: tick %d shield %.3f body %.3f",t,h2v.opponent.shield,h2v.opponent.body);
			capture_tick=t;
		}
		if (events.strikes && h2v.scripted)
			platform_log("H2 target: tick %d shield %.3f body %.3f",t,h2v.opponent.shield,h2v.opponent.body);
		h2v.kick=events.fired ? 1.f : fmaxf(0,h2v.kick-.4f);
		h2v.impact[3]=fmaxf(0,h2v.impact[3]-.25f);
		if (events.impacts)
		{
			memcpy(h2v.impact,events.contact,12);
			h2v.impact[3]=1;
		}
		if (h2v.scripted && h2v.equipped && (events.fired || events.reloaded || events.impacts || events.invalid || reload))
		{
			const struct h2_weapon_spawn *w=&h2v.weapons[h2v.equipped-1];
			platform_log("H2 shot: %d fired %u loaded %u spare %u reload %u added %u hits %u invalid %u z %.3f speed %.2f",t,
				events.fired,w->loaded,w->reserve,w->reload_ticks,events.reloaded,events.impacts,events.invalid,events.contact[2],w->shot.initial);
			if (events.impacts || events.reloaded) capture_tick=t;
		}
		h2v.use_held=take;
		h2v.drop_held=drop;
		if (h2v.scripted && (t==144 || t==160 || t==168 || t==176 || t==185 || t==224 || t==267))
		{
			platform_log("H2 inventory: tick %d at %.3f %.3f %.3f held %u",t,h2v.camera[0],h2v.camera[1],h2v.camera[2],h2v.equipped);
			capture_tick=t;
		}
		if (h2v.scripted && (state&4))
			platform_log("H2 view: placed wall tick %d at %.4f %.4f",t,h2v.camera[0],h2v.camera[1]);
		if (capture_tick) break;
		if (h2v.scripted && (t==12 || t==37 || t==64 || t==86))
		{
			capture_tick = t;
			platform_log("H2 view: tick %d eye %.4f %.4f %.4f grounded %d",t,h2v.camera[0],h2v.camera[1],h2v.camera[2],(state&2)!=0);
			break;
		}
	}
	float yaw = h2v.camera[3];
	h2v.pitch = fminf(1.55f,fmaxf(-1.55f,h2v.pitch));
	float eye[4] = {h2v.camera[0],h2v.camera[1],h2v.camera[2],h2v.pitch};
	float facing[4] = {cosf(yaw),sinf(yaw),(float)rect[2]/rect[3],0};
	bg_view_set(framebuffer,rect,TRUE);
	bgfx_set_view_clear(bg.view,BGFX_CLEAR_DEPTH|BGFX_CLEAR_COLOR,0x000000ff,1.f,0);
	int update_pose=h2v.rig && h2v.opponent_active && h2v.opponent.body>0 && !h2v.round_end &&
		h2v.posed_tick!=h2v.ticks && h2_view_rig_sample(h2v.rig,h2v.lateral,h2v.ticks-h2v.pose_start);
	if (update_pose) h2v.posed_tick=h2v.ticks;
	float held[3][4];
	if (h2v.equipped) bg_h2_held_rows(held);
	float rifle[3][4];
	unsigned armed=h2v.duel.active && h2v.opponent.body>0;
	unsigned gun=armed ? h2v.weapon_first+h2v.duel.slot-1 : 0;
	float grip[3][4];
	if (armed && h2_view_rig_weapon(h2v.rig,grip))
	{
		float (*body)[4]=h2v.rows[h2v.opponent_row];
		for (int r=0;r<3;r++)
			for (int j=0;j<4;j++)
				rifle[r][j]=body[r][0]*grip[0][j]+body[r][1]*grip[1][j]+body[r][2]*grip[2][j]+(j==3 ? body[r][3] : 0);
	}
	else if (armed)
	{
		float c=cosf(h2v.opponent.yaw), s=sinf(h2v.opponent.yaw);
		float cp=cosf(h2v.duel.pitch), sp=sinf(h2v.duel.pitch);
		float basis[3][3]={{c*cp,-s,-c*sp},{s*cp,c,-s*sp},{sp,0,cp}};
		for (int k=0;k<3;k++)
		{
			memcpy(rifle[k],basis[k],12);
			rifle[k][3]=h2v.opponent.position[k]+.18f*basis[k][0]-.09f*basis[k][1];
		}
		rifle[2][3]+=.36f;
	}
	for (int p=0; p<h2v.parts; p++)
	for (unsigned c=0; c<=h2v.part[p].copies; c++)
	{
		unsigned extra=c==h2v.part[p].copies;
		if (extra && (!armed || gun<h2v.part[p].first || gun-h2v.part[p].first>=c)) continue;
		unsigned index=extra ? gun : h2v.part[p].first+c;
		if (h2v.opponent_row && index==h2v.opponent_row && (!h2v.opponent_active || h2v.opponent.body<=0)) continue;
		float (*pose)[4]=extra ? rifle : h2v.equipped && index==h2v.weapon_first+h2v.equipped-1 ? held : h2v.rows[index];
		for (int k=0; k<3; k++) bgfx_set_uniform(h2v.row[k],pose[k],1);
		if (h2v.skin[p].bind)
		{
			if (update_pose)
			{
				const bgfx_memory_t *mem=bgfx_alloc(h2v.part[p].count*32);
				if (!mem) continue;
				for (unsigned i=0;i<h2v.part[p].count;i++)
				{
					unsigned char *src=h2v.skin[p].bind+i*40;
					unsigned char *dst=mem->data+i*32;
					memcpy(dst+12,src+12,20);
					h2_view_rig_transform(h2v.rig,(const float *)src,src+32,(float *)dst);
				}
				bgfx_update_dynamic_vertex_buffer(h2v.skin[p].buffer,0,mem);
				unsigned bit=1u<<(h2v.lateral+1);
				if (h2v.scripted && !(h2v.posed&bit))
					platform_log("H2 posed: direction %d tick %d vertices %u",h2v.lateral,h2v.ticks,h2v.part[p].count);
				h2v.posed|=bit;
			}
			bgfx_set_dynamic_vertex_buffer(0,h2v.skin[p].buffer,0,h2v.part[p].count);
		}
		else bgfx_set_vertex_buffer(0,h2v.part[p].buffer,0,h2v.part[p].count);
		bgfx_set_texture(0,bg.samplers[0],h2v.texture[h2v.part[p].slot].handle,UINT32_MAX);
		int light = h2v.part[p].light;
		if (light==-2) light = h2v.lights[index];
		float chart[4] = {h2v.hurt,1.f/rect[2],1.f/rect[3],light>=0 ? 1.f : 0.f};
		const float *prt=h2v.opponent.prt;
		int bump=h2v.part[p].bump;
		if (h2v.part[p].primary[3]>0)
		{
			float ambient[4]={prt[0],prt[1],prt[2],prt[13] || prt[14] || prt[15] ? 1.f : 0.f};
			float sun[4]={prt[4],prt[5],prt[6],bump>=0 ? 1.f : 0.f};
			float incident[4]={prt[13],prt[14],prt[15],0};
			bgfx_set_uniform(h2v.ambient,ambient,1);
			bgfx_set_uniform(h2v.sun,sun,1);
			bgfx_set_uniform(h2v.incident,incident,1);
			bgfx_set_uniform(h2v.specular,h2v.part[p].specular,1);
		}
		if (bump>=0) bgfx_set_texture(1,bg.samplers[1],h2v.texture[bump].handle,UINT32_MAX);
		else bgfx_set_texture(1,bg.samplers[1],h2v.texture[light>=0 ? light : h2v.part[p].slot].handle,
			BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
		bgfx_set_texture(2,bg.samplers[2],h2v.texture[h2v.part[p].detail].handle,UINT32_MAX);
		bgfx_set_texture(3,bg.samplers[3],h2v.texture[h2v.part[p].secondary].handle,UINT32_MAX);
		bgfx_set_uniform(h2v.primary,h2v.part[p].primary,1);
		bgfx_set_uniform(h2v.scale,h2v.part[p].scale,1);
		bgfx_set_uniform(h2v.blend,h2v.part[p].blend,1);
		float score[4]={h2v.wins,h2v.losses,h2v.match,0};
		bgfx_set_uniform(h2v.score,score,1);
		bgfx_set_uniform(h2v.contact,h2v.impact,1);
		bgfx_set_uniform(h2v.lighting,chart,1);
		bgfx_set_uniform(h2v.eye,eye,1);
		facing[3]=h2v.part[p].dome ? 1.f : 0.f;
		bgfx_set_uniform(h2v.facing,facing,1);
		bg_output_gamma_set(FALSE);
		bgfx_set_state(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_LESS,0);
		bgfx_submit(bg.view,program,0,BGFX_DISCARD_ALL);
	}
	bg.view_used = TRUE;
	target->written = ++bg.write_serial;
	if (h2v.enabled==1) platform_log("H2 view: submitted %ux%u",rect[2],rect[3]);
	h2v.enabled = 2;
	if (capture_tick && (!h2v.match || h2v.round_end) && *config_string("debug.screenshot_directory"))
	{
		char path[1024];
		int len = snprintf(path,sizeof(path),"%s/h2-view-%d.bmp",config_string("debug.screenshot_directory"),capture_tick);
		if (len>0 && len<(int)sizeof(path))
			bgfx_request_screen_shot((bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE,path);
	}
}
