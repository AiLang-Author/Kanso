static int g_repl_item_token;

void*
instantiate_deskbar_item(float max_width, float max_height)
{
	(void)max_width;
	(void)max_height;
	return &g_repl_item_token;
}
