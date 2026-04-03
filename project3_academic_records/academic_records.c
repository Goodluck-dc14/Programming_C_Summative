#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 50
#define MAX_COURSE 50
#define MAX_SUBJECTS 5
#define DATA_FILE "records.dat"

/**
 * struct Student - represents a student record
 * @id: unique student ID
 * @name: student name
 * @course: course name
 * @age: student age
 * @grades: array of subject grades
 * @num_grades: number of grades stored
 * @gpa: calculated GPA
 */
typedef struct Student
{
	int id;
	char name[MAX_NAME];
	char course[MAX_COURSE];
	int age;
	float grades[MAX_SUBJECTS];
	int num_grades;
	float gpa;
} Student;

/* Global dynamic array */
Student *students = NULL;
int student_count = 0;
int capacity = 0;

/* ========== UTILITY FUNCTIONS ========== */

/**
 * calculate_gpa - calculates GPA from grades
 * @s: pointer to student
 */
void calculate_gpa(Student *s)
{
	float sum = 0;
	int i;

	if (s->num_grades == 0)
	{
		s->gpa = 0.0;
		return;
	}

	for (i = 0; i < s->num_grades; i++)
		sum += s->grades[i];

	s->gpa = sum / s->num_grades;
}

/**
 * id_exists - checks if a student ID already exists
 * @id: the ID to check
 *
 * Return: 1 if exists, 0 if not
 */
int id_exists(int id)
{
	int i;

	for (i = 0; i < student_count; i++)
	{
		if (students[i].id == id)
			return (1);
	}

	return (0);
}

/**
 * ensure_capacity - ensures array has room for more students
 *
 * Return: 1 on success, 0 on failure
 */
int ensure_capacity(void)
{
	Student *tmp;

	if (student_count >= capacity)
	{
		capacity = (capacity == 0) ? 4 : capacity * 2;
		tmp = realloc(students, sizeof(Student) * capacity);
		if (tmp == NULL)
		{
			printf("Error: Memory allocation failed.\n");
			return (0);
		}
		students = tmp;
	}

	return (1);
}

/* ========== CRUD OPERATIONS ========== */

/**
 * add_student - adds a new student record
 */
void add_student(void)
{
	Student s;
	int i;

	printf("\n--- Add New Student ---\n");
	printf("Enter Student ID: ");
	if (scanf("%d", &s.id) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	if (id_exists(s.id))
	{
		printf("Error: Student ID %d already exists.\n", s.id);
		return;
	}

	printf("Enter Name: ");
	while (getchar() != '\n')
		;
	if (fgets(s.name, MAX_NAME, stdin) == NULL)
		return;
	s.name[strcspn(s.name, "\n")] = '\0';

	printf("Enter Course: ");
	if (fgets(s.course, MAX_COURSE, stdin) == NULL)
		return;
	s.course[strcspn(s.course, "\n")] = '\0';

	printf("Enter Age: ");
	if (scanf("%d", &s.age) != 1 || s.age < 1 || s.age > 120)
	{
		printf("Error: Invalid age.\n");
		while (getchar() != '\n')
			;
		return;
	}

	printf("Enter number of grades (1-%d): ", MAX_SUBJECTS);
	if (scanf("%d", &s.num_grades) != 1 ||
	    s.num_grades < 1 || s.num_grades > MAX_SUBJECTS)
	{
		printf("Error: Invalid number of grades.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < s.num_grades; i++)
	{
		printf("  Grade %d (0-100): ", i + 1);
		if (scanf("%f", &s.grades[i]) != 1 ||
		    s.grades[i] < 0 || s.grades[i] > 100)
		{
			printf("Error: Invalid grade.\n");
			while (getchar() != '\n')
				;
			return;
		}
	}

	calculate_gpa(&s);

	if (!ensure_capacity())
		return;

	students[student_count] = s;
	student_count++;
	printf("Student added successfully. GPA: %.2f\n", s.gpa);
}

/**
 * display_student - prints one student record
 * @s: pointer to student
 */
void display_student(Student *s)
{
	int i;

	printf("  ID: %d | Name: %s | Course: %s | Age: %d | GPA: %.2f\n",
	       s->id, s->name, s->course, s->age, s->gpa);
	printf("    Grades: ");
	for (i = 0; i < s->num_grades; i++)
	{
		printf("%.1f", s->grades[i]);
		if (i < s->num_grades - 1)
			printf(", ");
	}
	printf("\n");
}

/**
 * display_all - displays all student records
 */
void display_all(void)
{
	int i;

	printf("\n--- All Student Records (%d) ---\n", student_count);
	if (student_count == 0)
	{
		printf("  No records found.\n");
		return;
	}

	for (i = 0; i < student_count; i++)
		display_student(&students[i]);
}

/**
 * update_student - updates an existing student record
 */
void update_student(void)
{
	int id, i, found = -1;
	Student *s;

	printf("\nEnter Student ID to update: ");
	if (scanf("%d", &id) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < student_count; i++)
	{
		if (students[i].id == id)
		{
			found = i;
			break;
		}
	}

	if (found == -1)
	{
		printf("Student ID %d not found.\n", id);
		return;
	}

	s = &students[found];
	printf("Current record:\n");
	display_student(s);

	printf("Enter new Name (or press Enter to keep): ");
	while (getchar() != '\n')
		;
	{
		char buf[MAX_NAME];

		if (fgets(buf, MAX_NAME, stdin) != NULL)
		{
			buf[strcspn(buf, "\n")] = '\0';
			if (strlen(buf) > 0)
				strcpy(s->name, buf);
		}
	}

	printf("Enter new Course (or press Enter to keep): ");
	{
		char buf[MAX_COURSE];

		if (fgets(buf, MAX_COURSE, stdin) != NULL)
		{
			buf[strcspn(buf, "\n")] = '\0';
			if (strlen(buf) > 0)
				strcpy(s->course, buf);
		}
	}

	printf("Update grades? (1=yes, 0=no): ");
	{
		int choice;

		if (scanf("%d", &choice) == 1 && choice == 1)
		{
			printf("Enter number of grades (1-%d): ", MAX_SUBJECTS);
			if (scanf("%d", &s->num_grades) != 1 ||
			    s->num_grades < 1 || s->num_grades > MAX_SUBJECTS)
			{
				printf("Error: Invalid number.\n");
				while (getchar() != '\n')
					;
				return;
			}

			for (i = 0; i < s->num_grades; i++)
			{
				printf("  Grade %d (0-100): ", i + 1);
				if (scanf("%f", &s->grades[i]) != 1 ||
				    s->grades[i] < 0 || s->grades[i] > 100)
				{
					printf("Error: Invalid grade.\n");
					while (getchar() != '\n')
						;
					return;
				}
			}
			calculate_gpa(s);
		}
	}

	printf("Student updated successfully.\n");
}

/**
 * delete_student - deletes a student record
 */
void delete_student(void)
{
	int id, i, found = -1;

	printf("\nEnter Student ID to delete: ");
	if (scanf("%d", &id) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < student_count; i++)
	{
		if (students[i].id == id)
		{
			found = i;
			break;
		}
	}

	if (found == -1)
	{
		printf("Student ID %d not found.\n", id);
		return;
	}

	for (i = found; i < student_count - 1; i++)
		students[i] = students[i + 1];

	student_count--;
	printf("Student ID %d deleted.\n", id);
}

/* ========== SEARCH FUNCTIONS ========== */

/**
 * search_by_id - searches for a student by ID
 */
void search_by_id(void)
{
	int id, i;

	printf("\nEnter Student ID to search: ");
	if (scanf("%d", &id) != 1)
	{
		printf("Error: Invalid input.\n");
		while (getchar() != '\n')
			;
		return;
	}

	for (i = 0; i < student_count; i++)
	{
		if (students[i].id == id)
		{
			printf("Found:\n");
			display_student(&students[i]);
			return;
		}
	}

	printf("Student ID %d not found.\n", id);
}

/**
 * search_by_name - searches for a student by name
 */
void search_by_name(void)
{
	char name[MAX_NAME];
	int i, found = 0;

	printf("\nEnter name to search: ");
	while (getchar() != '\n')
		;
	if (fgets(name, MAX_NAME, stdin) == NULL)
		return;
	name[strcspn(name, "\n")] = '\0';

	for (i = 0; i < student_count; i++)
	{
		if (strstr(students[i].name, name) != NULL)
		{
			display_student(&students[i]);
			found = 1;
		}
	}

	if (!found)
		printf("No students found matching '%s'.\n", name);
}

/* ========== SORTING FUNCTIONS ========== */

/**
 * sort_by_gpa - sorts students by GPA descending
 */
void sort_by_gpa(void)
{
	int i, j;
	Student temp;

	for (i = 0; i < student_count - 1; i++)
	{
		for (j = 0; j < student_count - i - 1; j++)
		{
			if (students[j].gpa < students[j + 1].gpa)
			{
				temp = students[j];
				students[j] = students[j + 1];
				students[j + 1] = temp;
			}
		}
	}

	printf("Sorted by GPA (descending).\n");
	display_all();
}

/**
 * sort_by_name - sorts students by name alphabetically
 */
void sort_by_name(void)
{
	int i, j;
	Student temp;

	for (i = 0; i < student_count - 1; i++)
	{
		for (j = 0; j < student_count - i - 1; j++)
		{
			if (strcmp(students[j].name, students[j + 1].name) > 0)
			{
				temp = students[j];
				students[j] = students[j + 1];
				students[j + 1] = temp;
			}
		}
	}

	printf("Sorted by name.\n");
	display_all();
}

/**
 * sort_by_id - sorts students by ID ascending
 */
void sort_by_id(void)
{
	int i, j;
	Student temp;

	for (i = 0; i < student_count - 1; i++)
	{
		for (j = 0; j < student_count - i - 1; j++)
		{
			if (students[j].id > students[j + 1].id)
			{
				temp = students[j];
				students[j] = students[j + 1];
				students[j + 1] = temp;
			}
		}
	}

	printf("Sorted by ID.\n");
	display_all();
}

/* ========== ANALYSIS FUNCTIONS ========== */

/**
 * performance_report - generates performance analysis report
 */
void performance_report(void)
{
	int i;
	float sum = 0, highest = -1, lowest = 101;
	int high_idx = 0, low_idx = 0;
	float median;
	Student *sorted_copy;

	if (student_count == 0)
	{
		printf("No records for analysis.\n");
		return;
	}

	printf("\n--- Performance Analysis Report ---\n");

	for (i = 0; i < student_count; i++)
	{
		sum += students[i].gpa;
		if (students[i].gpa > highest)
		{
			highest = students[i].gpa;
			high_idx = i;
		}
		if (students[i].gpa < lowest)
		{
			lowest = students[i].gpa;
			low_idx = i;
		}
	}

	printf("  Class Average GPA: %.2f\n", sum / student_count);
	printf("  Highest GPA: %.2f (%s)\n",
	       highest, students[high_idx].name);
	printf("  Lowest GPA: %.2f (%s)\n",
	       lowest, students[low_idx].name);

	/* Median */
	sorted_copy = malloc(sizeof(Student) * student_count);
	if (sorted_copy != NULL)
	{
		int j;
		Student temp;

		memcpy(sorted_copy, students,
		       sizeof(Student) * student_count);
		for (i = 0; i < student_count - 1; i++)
		{
			for (j = 0; j < student_count - i - 1; j++)
			{
				if (sorted_copy[j].gpa > sorted_copy[j + 1].gpa)
				{
					temp = sorted_copy[j];
					sorted_copy[j] = sorted_copy[j + 1];
					sorted_copy[j + 1] = temp;
				}
			}
		}

		if (student_count % 2 == 0)
			median = (sorted_copy[student_count / 2 - 1].gpa +
				  sorted_copy[student_count / 2].gpa) / 2;
		else
			median = sorted_copy[student_count / 2].gpa;

		printf("  Median GPA: %.2f\n", median);
		free(sorted_copy);
	}

	/* Top 3 students */
	printf("\n  Top 3 Students:\n");
	{
		int shown = 0;
		float max_gpa;
		int max_idx;
		int *used = calloc(student_count, sizeof(int));

		if (used != NULL)
		{
			while (shown < 3 && shown < student_count)
			{
				max_gpa = -1;
				max_idx = -1;
				for (i = 0; i < student_count; i++)
				{
					if (!used[i] && students[i].gpa > max_gpa)
					{
						max_gpa = students[i].gpa;
						max_idx = i;
					}
				}
				if (max_idx >= 0)
				{
					printf("    %d. %s - GPA: %.2f\n",
					       shown + 1,
					       students[max_idx].name,
					       students[max_idx].gpa);
					used[max_idx] = 1;
				}
				shown++;
			}
			free(used);
		}
	}

	printf("-----------------------------------\n");
}

/* ========== FILE OPERATIONS ========== */

/**
 * save_to_file - saves all records to file
 */
void save_to_file(void)
{
	FILE *fp;

	fp = fopen(DATA_FILE, "wb");
	if (fp == NULL)
	{
		printf("Error: Cannot open file for writing.\n");
		return;
	}

	fwrite(&student_count, sizeof(int), 1, fp);
	if (student_count > 0)
		fwrite(students, sizeof(Student), student_count, fp);

	fclose(fp);
	printf("Records saved to %s (%d records).\n",
	       DATA_FILE, student_count);
}

/**
 * load_from_file - loads records from file
 */
void load_from_file(void)
{
	FILE *fp;
	int count;
	Student *tmp;

	fp = fopen(DATA_FILE, "rb");
	if (fp == NULL)
	{
		printf("No saved records found.\n");
		return;
	}

	if (fread(&count, sizeof(int), 1, fp) != 1)
	{
		printf("Error: Invalid file format.\n");
		fclose(fp);
		return;
	}

	if (count > 0)
	{
		tmp = malloc(sizeof(Student) * count);
		if (tmp == NULL)
		{
			printf("Error: Memory allocation failed.\n");
			fclose(fp);
			return;
		}

		if ((int)fread(tmp, sizeof(Student), count, fp) != count)
		{
			printf("Error: Failed to read records.\n");
			free(tmp);
			fclose(fp);
			return;
		}

		free(students);
		students = tmp;
		student_count = count;
		capacity = count;
	}

	fclose(fp);
	printf("Loaded %d records from %s.\n", count, DATA_FILE);
}

/* ========== MAIN MENU ========== */

/**
 * main - entry point for academic records analyzer
 *
 * Return: 0 on success
 */
int main(void)
{
	int choice;

	printf("=== Academic Records Analyzer ===\n");
	load_from_file();

	while (1)
	{
		printf("\n--- Main Menu ---\n");
		printf("1) Add Student\n");
		printf("2) Display All Students\n");
		printf("3) Update Student\n");
		printf("4) Delete Student\n");
		printf("5) Search by ID\n");
		printf("6) Search by Name\n");
		printf("7) Sort by GPA\n");
		printf("8) Sort by Name\n");
		printf("9) Sort by ID\n");
		printf("10) Performance Report\n");
		printf("11) Save Records\n");
		printf("12) Load Records\n");
		printf("0) Exit\n");
		printf("Choice: ");

		if (scanf("%d", &choice) != 1)
		{
			printf("Invalid input.\n");
			while (getchar() != '\n')
				;
			continue;
		}

		switch (choice)
		{
		case 1: add_student(); break;
		case 2: display_all(); break;
		case 3: update_student(); break;
		case 4: delete_student(); break;
		case 5: search_by_id(); break;
		case 6: search_by_name(); break;
		case 7: sort_by_gpa(); break;
		case 8: sort_by_name(); break;
		case 9: sort_by_id(); break;
		case 10: performance_report(); break;
		case 11: save_to_file(); break;
		case 12: load_from_file(); break;
		case 0:
			save_to_file();
			free(students);
			printf("Goodbye!\n");
			return (0);
		default:
			printf("Invalid choice.\n");
		}
	}
}