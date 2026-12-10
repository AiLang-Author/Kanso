// Process entry. The BServer lives in the static library so the link
// probe can see it. main stays out of that archive.
extern int mount_server_main();

int
main()
{
	return mount_server_main();
}
