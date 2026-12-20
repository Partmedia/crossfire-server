/* toolkit_server.c */

/**
 * Create a unique temporary directory for localdir. This ensures that parallel
 * tests do not race with each other.
 */
void init_test_localdir(void);

/**
 * Clean temporary account-related files, put into /tmp.
 */
void clean_test_account_data(void);
