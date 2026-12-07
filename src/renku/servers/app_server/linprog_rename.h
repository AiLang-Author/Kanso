/* The interface kit's layouter defines the same free function. Rename the
 * copy compiled into app_server so both archives can be linked together.
 */
#define compute_dependencies renku_linprog_compute_dependencies
