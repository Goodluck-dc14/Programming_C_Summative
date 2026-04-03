#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <curl/curl.h>

#define MAX_URL 512
#define MAX_URLS 50
#define MAX_FILENAME 64

/**
 * struct ThreadData - data passed to each thread
 * @url: URL to fetch
 * @thread_id: unique thread identifier
 * @output_file: filename to save content
 * @success: 1 if fetch succeeded, 0 if failed
 */
typedef struct ThreadData
{
	char url[MAX_URL];
	int thread_id;
	char output_file[MAX_FILENAME];
	int success;
} ThreadData;

/**
 * struct MemoryBuffer - holds downloaded data
 * @data: pointer to data buffer
 * @size: current size of data
 */
typedef struct MemoryBuffer
{
	char *data;
	size_t size;
} MemoryBuffer;

/**
 * write_callback - callback function for curl to store data
 * @contents: received data
 * @size: size of each element
 * @nmemb: number of elements
 * @userp: user pointer to MemoryBuffer
 *
 * Return: number of bytes processed
 */
size_t write_callback(void *contents, size_t size,
		      size_t nmemb, void *userp)
{
	size_t total = size * nmemb;
	MemoryBuffer *mem = (MemoryBuffer *)userp;
	char *ptr;

	ptr = realloc(mem->data, mem->size + total + 1);
	if (ptr == NULL)
	{
		printf("Error: realloc failed\n");
		return (0);
	}

	mem->data = ptr;
	memcpy(&(mem->data[mem->size]), contents, total);
	mem->size += total;
	mem->data[mem->size] = '\0';

	return (total);
}

/**
 * fetch_url - thread function that fetches a URL
 * @arg: pointer to ThreadData
 *
 * Return: NULL
 */
void *fetch_url(void *arg)
{
	ThreadData *td = (ThreadData *)arg;
	CURL *curl;
	CURLcode res;
	MemoryBuffer buffer;
	FILE *fp;

	buffer.data = malloc(1);
	buffer.size = 0;

	if (buffer.data == NULL)
	{
		printf("[Thread %d] Error: Memory allocation failed\n",
		       td->thread_id);
		td->success = 0;
		return (NULL);
	}

	curl = curl_easy_init();
	if (curl == NULL)
	{
		printf("[Thread %d] Error: curl_easy_init failed\n",
		       td->thread_id);
		free(buffer.data);
		td->success = 0;
		return (NULL);
	}

	curl_easy_setopt(curl, CURLOPT_URL, td->url);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&buffer);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

	printf("[Thread %d] Fetching: %s\n", td->thread_id, td->url);

	res = curl_easy_perform(curl);

	if (res != CURLE_OK)
	{
		printf("[Thread %d] Error: %s - %s\n",
		       td->thread_id, td->url,
		       curl_easy_strerror(res));
		td->success = 0;
	}
	else
	{
		fp = fopen(td->output_file, "w");
		if (fp == NULL)
		{
			printf("[Thread %d] Error: Cannot create %s\n",
			       td->thread_id, td->output_file);
			td->success = 0;
		}
		else
		{
			fwrite(buffer.data, 1, buffer.size, fp);
			fclose(fp);
			printf("[Thread %d] Saved to %s (%zu bytes)\n",
			       td->thread_id, td->output_file,
			       buffer.size);
			td->success = 1;
		}
	}

	curl_easy_cleanup(curl);
	free(buffer.data);

	return (NULL);
}

/**
 * load_urls - reads URLs from a file
 * @filename: path to the URL file
 * @urls: array to store URLs
 * @count: pointer to store number of URLs read
 *
 * Return: 1 on success, 0 on failure
 */
int load_urls(const char *filename, char urls[][MAX_URL], int *count)
{
	FILE *fp;
	char line[MAX_URL];

	fp = fopen(filename, "r");
	if (fp == NULL)
	{
		printf("Error: Cannot open %s\n", filename);
		return (0);
	}

	*count = 0;
	while (fgets(line, MAX_URL, fp) != NULL && *count < MAX_URLS)
	{
		line[strcspn(line, "\n\r")] = '\0';
		if (strlen(line) > 0)
		{
			strcpy(urls[*count], line);
			(*count)++;
		}
	}

	fclose(fp);
	return (1);
}

/**
 * main - entry point for web scraper
 * @argc: argument count
 * @argv: argument vector
 *
 * Return: 0 on success, 1 on failure
 */
int main(int argc, char *argv[])
{
	char urls[MAX_URLS][MAX_URL];
	int url_count = 0;
	pthread_t threads[MAX_URLS];
	ThreadData thread_data[MAX_URLS];
	int i;
	int success_count = 0, fail_count = 0;

	if (argc != 2)
	{
		printf("Usage: %s <url_file>\n", argv[0]);
		return (1);
	}

	curl_global_init(CURL_GLOBAL_ALL);

	if (!load_urls(argv[1], urls, &url_count))
		return (1);

	if (url_count == 0)
	{
		printf("No URLs found in %s\n", argv[1]);
		return (1);
	}

	printf("=== Multi-threaded Web Scraper ===\n");
	printf("Fetching %d URLs...\n\n", url_count);

	/* Create threads */
	for (i = 0; i < url_count; i++)
	{
		strcpy(thread_data[i].url, urls[i]);
		thread_data[i].thread_id = i + 1;
		sprintf(thread_data[i].output_file, "output_%d.html", i + 1);
		thread_data[i].success = 0;

		if (pthread_create(&threads[i], NULL,
				   fetch_url, &thread_data[i]) != 0)
		{
			printf("Error: Failed to create thread %d\n", i + 1);
			thread_data[i].success = 0;
		}
	}

	/* Wait for all threads to finish */
	for (i = 0; i < url_count; i++)
		pthread_join(threads[i], NULL);

	/* Summary */
	printf("\n=== Scraping Complete ===\n");
	for (i = 0; i < url_count; i++)
	{
		if (thread_data[i].success)
			success_count++;
		else
			fail_count++;
	}

	printf("Success: %d | Failed: %d | Total: %d\n",
	       success_count, fail_count, url_count);

	curl_global_cleanup();

	return (0);
}