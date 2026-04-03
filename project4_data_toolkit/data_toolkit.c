#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LABEL 30
#define DATA_FILE "dataset.txt"

/**
 * struct Dataset - holds a dynamic array of doubles
 * @data: pointer to the data array
 * @size: current number of elements
 * @capacity: allocated capacity
 */
typedef struct Dataset
{
	double *data;
	int size;
	int capacity;
} Dataset;

/**
 * typedef op_func - function pointer type for operations
 */
typedef void (*op_func)(Dataset *);

/**
 * struct Operation - maps a label to a function pointer
 * @label: menu label
 * @func: function to execute
 */
typedef struct Operation
{
	char label[MAX_LABEL];
	op_func func;
} Operation;

/* Global dataset */
Dataset dataset = {NULL, 0, 0};

/* ========== DATASET MANAGEMENT ========== */

/**
 * ensure_capacity - ensures dataset can hold more elements
 *
 * Return: 1 on success, 0 on failure
 */
int ensure_capacity(void)
{
	double *tmp;
	int new_cap;

	if (dataset.size >= dataset.capacity)
	{
		new_cap = (dataset.capacity == 0) ? 8 : dataset.capacity * 2;
		tmp = realloc(dataset.data, sizeof(double) * new_cap);
		if (tmp == NULL)
		{
			printf("Error: Memory allocation failed.\n");
			return (0);
		}
		dataset.data = tmp;
		dataset.capacity = new_cap;
	}

	return (1);
}

/**
 * create_dataset - creates a new dataset from user input
 * @ds: pointer to dataset (unused, uses global)
 */
void create_dataset(Dataset *ds)
{
	int n, i;
	double val;

	(void)ds;

	/* Reset */
	free(dataset.data);
	dataset.data = NULL;
	dataset.size = 0;
	dataset.capacity = 0;

	printf("Enter number of elements: ");
	if (scanf("%d", &n) != 1 || n < 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < n; i++)
	{
		printf("  Element %d: ", i + 1);
		if (scanf("%lf", &val) != 1)
		{
			printf("Error: Invalid number.\n");
			while (getchar() != '\n')
				;
			return;
		}
		if (!ensure_capacity())
			return;
		dataset.data[dataset.size++] = val;
	}

	printf("Dataset created with %d elements.\n", dataset.size);
}

/**
 * display_dataset - prints current dataset
 * @ds: pointer to dataset
 */
void display_dataset(Dataset *ds)
{
	int i;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Dataset is empty.\n");
		return;
	}

	printf("\nDataset (%d elements): [ ", dataset.size);
	for (i = 0; i < dataset.size; i++)
	{
		printf("%.2f", dataset.data[i]);
		if (i < dataset.size - 1)
			printf(", ");
	}
	printf(" ]\n");
}

/**
 * reset_dataset - frees and resets the dataset
 * @ds: pointer to dataset
 */
void reset_dataset(Dataset *ds)
{
	(void)ds;

	free(dataset.data);
	dataset.data = NULL;
	dataset.size = 0;
	dataset.capacity = 0;
	printf("Dataset reset.\n");
}

/* ========== STATISTICAL OPERATIONS ========== */

/**
 * compute_sum_avg - computes sum and average
 * @ds: pointer to dataset
 */
void compute_sum_avg(Dataset *ds)
{
	double sum = 0;
	int i;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	for (i = 0; i < dataset.size; i++)
		sum += dataset.data[i];

	printf("Sum: %.2f\n", sum);
	printf("Average: %.2f\n", sum / dataset.size);
}

/**
 * find_min_max - finds minimum and maximum values
 * @ds: pointer to dataset
 */
void find_min_max(Dataset *ds)
{
	double min, max;
	int i;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	min = dataset.data[0];
	max = dataset.data[0];

	for (i = 1; i < dataset.size; i++)
	{
		if (dataset.data[i] < min)
			min = dataset.data[i];
		if (dataset.data[i] > max)
			max = dataset.data[i];
	}

	printf("Minimum: %.2f\n", min);
	printf("Maximum: %.2f\n", max);
}

/* ========== CALLBACK FUNCTIONS ========== */

/**
 * filter_above_threshold - callback: filters values above threshold
 * @ds: pointer to dataset
 */
void filter_above_threshold(Dataset *ds)
{
	double threshold;
	int i, new_size = 0;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	printf("Enter threshold value: ");
	if (scanf("%lf", &threshold) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < dataset.size; i++)
	{
		if (dataset.data[i] > threshold)
			dataset.data[new_size++] = dataset.data[i];
	}

	printf("Filtered: %d -> %d elements (above %.2f)\n",
	       dataset.size, new_size, threshold);
	dataset.size = new_size;
}

/**
 * apply_scaling - callback: scales all elements by a factor
 * @ds: pointer to dataset
 */
void apply_scaling(Dataset *ds)
{
	double factor;
	int i;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	printf("Enter scaling factor: ");
	if (scanf("%lf", &factor) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < dataset.size; i++)
		dataset.data[i] *= factor;

	printf("Scaled all elements by %.2f\n", factor);
	display_dataset(NULL);
}

/* ========== SORTING WITH FUNCTION POINTERS ========== */

/**
 * cmp_ascending - comparison function for ascending sort
 * @a: first value
 * @b: second value
 *
 * Return: positive if a > b, negative if a < b, 0 if equal
 */
int cmp_ascending(const void *a, const void *b)
{
	double da = *(const double *)a;
	double db = *(const double *)b;

	if (da > db)
		return (1);
	if (da < db)
		return (-1);
	return (0);
}

/**
 * cmp_descending - comparison function for descending sort
 * @a: first value
 * @b: second value
 *
 * Return: negative if a > b, positive if a < b
 */
int cmp_descending(const void *a, const void *b)
{
	return (cmp_ascending(b, a));
}

/**
 * sort_dataset - sorts using a comparison function pointer
 * @ds: pointer to dataset
 */
void sort_dataset(Dataset *ds)
{
	int choice;
	int (*cmp)(const void *, const void *);

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	printf("Sort order: 1) Ascending  2) Descending\nChoice: ");
	if (scanf("%d", &choice) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	if (choice == 1)
		cmp = cmp_ascending;
	else if (choice == 2)
		cmp = cmp_descending;
	else
	{
		printf("Invalid choice.\n");
		return;
	}

	qsort(dataset.data, dataset.size, sizeof(double), cmp);
	printf("Dataset sorted.\n");
	display_dataset(NULL);
}

/**
 * search_value - searches for a value in the dataset
 * @ds: pointer to dataset
 */
void search_value(Dataset *ds)
{
	double target;
	int i;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	printf("Enter value to search: ");
	if (scanf("%lf", &target) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < dataset.size; i++)
	{
		if (dataset.data[i] == target)
		{
			printf("Found %.2f at index %d\n", target, i);
			return;
		}
	}

	printf("Value %.2f not found.\n", target);
}

/* ========== FILE OPERATIONS ========== */

/**
 * load_from_file - loads dataset from file
 * @ds: pointer to dataset
 */
void load_from_file(Dataset *ds)
{
	FILE *fp;
	double val;

	(void)ds;

	fp = fopen(DATA_FILE, "r");
	if (fp == NULL)
	{
		printf("Error: Cannot open %s\n", DATA_FILE);
		return;
	}

	free(dataset.data);
	dataset.data = NULL;
	dataset.size = 0;
	dataset.capacity = 0;

	while (fscanf(fp, "%lf", &val) == 1)
	{
		if (!ensure_capacity())
		{
			fclose(fp);
			return;
		}
		dataset.data[dataset.size++] = val;
	}

	fclose(fp);
	printf("Loaded %d elements from %s\n", dataset.size, DATA_FILE);
}

/**
 * save_to_file - saves dataset to file
 * @ds: pointer to dataset
 */
void save_to_file(Dataset *ds)
{
	FILE *fp;
	int i;

	(void)ds;

	if (dataset.size == 0)
	{
		printf("Error: Dataset is empty.\n");
		return;
	}

	fp = fopen(DATA_FILE, "w");
	if (fp == NULL)
	{
		printf("Error: Cannot open file for writing.\n");
		return;
	}

	for (i = 0; i < dataset.size; i++)
		fprintf(fp, "%.2f\n", dataset.data[i]);

	fclose(fp);
	printf("Saved %d elements to %s\n", dataset.size, DATA_FILE);
}

/* ========== DYNAMIC DISPATCHER ========== */

/**
 * main - entry point with dynamic function dispatch
 *
 * Return: 0 on success
 */
int main(void)
{
	int choice, i;

	/* Function pointer dispatch table */
	Operation ops[] = {
		{"Create/Load Dataset", create_dataset},
		{"Display Dataset", display_dataset},
		{"Compute Sum & Average", compute_sum_avg},
		{"Find Min & Max", find_min_max},
		{"Filter (above threshold)", filter_above_threshold},
		{"Apply Transformation (scale)", apply_scaling},
		{"Sort Dataset", sort_dataset},
		{"Search Value", search_value},
		{"Save to File", save_to_file},
		{"Load from File", load_from_file},
		{"Reset Dataset", reset_dataset}
	};

	int num_ops = sizeof(ops) / sizeof(ops[0]);

	printf("=== Data Analysis Toolkit ===\n");

	while (1)
	{
		printf("\n--- Menu ---\n");
		for (i = 0; i < num_ops; i++)
			printf("%d) %s\n", i + 1, ops[i].label);
		printf("0) Exit\n");
		printf("Choice: ");

		if (scanf("%d", &choice) != 1)
		{
			printf("Error: Invalid input.\n");
			while (getchar() != '\n')
				;
			continue;
		}

		if (choice == 0)
		{
			free(dataset.data);
			printf("Goodbye!\n");
			return (0);
		}

		if (choice < 1 || choice > num_ops)
		{
			printf("Invalid choice.\n");
			continue;
		}

		/* Dynamic dispatch using function pointer */
		ops[choice - 1].func(&dataset);
	}
}