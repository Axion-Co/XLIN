/*
 *  xlinpm_list.h
 *
 *  Copyright (c) 2006-2025 Pacman Development Team <pacman-dev@lists.archlinux.org>
 *  Copyright (c) 2002-2006 by Judd Vinet <jvinet@zeroflux.org>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */


#ifndef XLINPM_LIST_H
#define XLINPM_LIST_H

#include <stdlib.h> /* size_t */

/* Note: xlinpm_list.{c,h} are intended to be standalone files. Do not include
 * any other libxlinpm headers.
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @ingroup libxlinpm
 * @addtogroup libxlinpm_list libxlinpm_list(3)
 * @brief Functions to manipulate xlinpm_list_t lists.
 *
 * These functions are designed to create, destroy, and modify lists of
 * type xlinpm_list_t. This is an internal list type used by libxlinpm that is
 * publicly exposed for use by frontends if desired.
 *
 * It is exposed so front ends can use it to prevent the need to reimplement
 * lists of their own; however, it is not required that the front end uses
 * it.
 * @{
 */

/** A doubly linked list */
typedef struct _xlinpm_list_t {
	/** data held by the list node */
	void *data;
	/** pointer to the previous node */
	struct _xlinpm_list_t *prev;
	/** pointer to the next node */
	struct _xlinpm_list_t *next;
} xlinpm_list_t;

/** Frees a list and its contents */
#define FREELIST(p) do { xlinpm_list_free_inner(p, free); xlinpm_list_free(p); p = NULL; } while(0)

/** item deallocation callback.
 * @param item the item to free
 */
typedef void (*xlinpm_list_fn_free)(void * item);

/** item comparison callback */
typedef int (*xlinpm_list_fn_cmp)(const void *, const void *);

/* allocation */

/** Free a list, but not the contained data.
 *
 * @param list the list to free
 */
void xlinpm_list_free(xlinpm_list_t *list);

/** Free the internal data of a list structure but not the list itself.
 *
 * @param list the list to free
 * @param fn a free function for the internal data
 */
void xlinpm_list_free_inner(xlinpm_list_t *list, xlinpm_list_fn_free fn);

/* item mutators */

/** Add a new item to the end of the list.
 *
 * @param list the list to add to
 * @param data the new item to be added to the list
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_add(xlinpm_list_t *list, void *data);

/**
 * @brief Add a new item to the end of the list.
 *
 * @param list the list to add to
 * @param data the new item to be added to the list
 *
 * @return the newly added item
 */
xlinpm_list_t *xlinpm_list_append(xlinpm_list_t **list, void *data);

/**
 * @brief Duplicate and append a string to a list.
 *
 * @param list the list to append to
 * @param data the string to duplicate and append
 *
 * @return the newly added item
 */
xlinpm_list_t *xlinpm_list_append_strdup(xlinpm_list_t **list, const char *data);

/**
 * @brief Add items to a list in sorted order.
 *
 * @param list the list to add to
 * @param data the new item to be added to the list
 * @param fn   the comparison function to use to determine order
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_add_sorted(xlinpm_list_t *list, void *data, xlinpm_list_fn_cmp fn);

/**
 * @brief Join two lists.
 * The two lists must be independent. Do not free the original lists after
 * calling this function, as this is not a copy operation. The list pointers
 * passed in should be considered invalid after calling this function.
 *
 * @param first  the first list
 * @param second the second list
 *
 * @return the resultant joined list
 */
xlinpm_list_t *xlinpm_list_join(xlinpm_list_t *first, xlinpm_list_t *second);

/**
 * @brief Merge the two sorted sublists into one sorted list.
 *
 * @param left  the first list
 * @param right the second list
 * @param fn    comparison function for determining merge order
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_mmerge(xlinpm_list_t *left, xlinpm_list_t *right, xlinpm_list_fn_cmp fn);

/**
 * @brief Sort a list of size `n` using mergesort algorithm.
 *
 * @param list the list to sort
 * @param n    the size of the list
 * @param fn   the comparison function for determining order
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_msort(xlinpm_list_t *list, size_t n, xlinpm_list_fn_cmp fn);

/**
 * @brief Remove an item from the list.
 * item is not freed; this is the responsibility of the caller.
 *
 * @param haystack the list to remove the item from
 * @param item the item to remove from the list
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_remove_item(xlinpm_list_t *haystack, xlinpm_list_t *item);

/**
 * @brief Remove an item from the list.
 *
 * @param haystack the list to remove the item from
 * @param needle   the data member of the item we're removing
 * @param fn       the comparison function for searching
 * @param data     output parameter containing data of the removed item
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_remove(xlinpm_list_t *haystack, const void *needle, xlinpm_list_fn_cmp fn, void **data);

/**
 * @brief Remove a string from a list.
 *
 * @param haystack the list to remove the item from
 * @param needle   the data member of the item we're removing
 * @param data     output parameter containing data of the removed item
 *
 * @return the resultant list
 */
xlinpm_list_t *xlinpm_list_remove_str(xlinpm_list_t *haystack, const char *needle, char **data);

/**
 * @brief Create a new list without any duplicates.
 *
 * This does NOT copy data members.
 *
 * @param list the list to copy
 *
 * @return a new list containing non-duplicate items
 */
xlinpm_list_t *xlinpm_list_remove_dupes(const xlinpm_list_t *list);

/**
 * @brief Copy a string list, including data.
 *
 * @param list the list to copy
 *
 * @return a copy of the original list
 */
xlinpm_list_t *xlinpm_list_strdup(const xlinpm_list_t *list);

/**
 * @brief Copy a list, without copying data.
 *
 * @param list the list to copy
 *
 * @return a copy of the original list
 */
xlinpm_list_t *xlinpm_list_copy(const xlinpm_list_t *list);

/**
 * @brief Copy a list and copy the data.
 * Note that the data elements to be copied should not contain pointers
 * and should also be of constant size.
 *
 * @param list the list to copy
 * @param size the size of each data element
 *
 * @return a copy of the original list, data copied as well
 */
xlinpm_list_t *xlinpm_list_copy_data(const xlinpm_list_t *list, size_t size);

/**
 * @brief Create a new list in reverse order.
 *
 * @param list the list to copy
 *
 * @return a new list in reverse order
 */
xlinpm_list_t *xlinpm_list_reverse(xlinpm_list_t *list);

/* item accessors */


/**
 * @brief Return nth element from list (starting from 0).
 *
 * @param list the list
 * @param n    the index of the item to find (n < xlinpm_list_count(list) IS needed)
 *
 * @return an xlinpm_list_t node for index `n`
 */
xlinpm_list_t *xlinpm_list_nth(const xlinpm_list_t *list, size_t n);

/**
 * @brief Get the next element of a list.
 *
 * @param list the list node
 *
 * @return the next element, or NULL when no more elements exist
 */
xlinpm_list_t *xlinpm_list_next(const xlinpm_list_t *list);

/**
 * @brief Get the previous element of a list.
 *
 * @param list the list head
 *
 * @return the previous element, or NULL when no previous element exist
 */
xlinpm_list_t *xlinpm_list_previous(const xlinpm_list_t *list);

/**
 * @brief Get the last item in the list.
 *
 * @param list the list
 *
 * @return the last element in the list
 */
xlinpm_list_t *xlinpm_list_last(const xlinpm_list_t *list);

/* misc */

/**
 * @brief Get the number of items in a list.
 *
 * @param list the list
 *
 * @return the number of list items
 */
size_t xlinpm_list_count(const xlinpm_list_t *list);

/**
 * @brief Find an item in a list.
 *
 * @param needle   the item to search
 * @param haystack the list
 * @param fn       the comparison function for searching (!= NULL)
 *
 * @return `needle` if found, NULL otherwise
 */
void *xlinpm_list_find(const xlinpm_list_t *haystack, const void *needle, xlinpm_list_fn_cmp fn);

/**
 * @brief Find an item in a list.
 *
 * Search for the item whose data matches that of the `needle`.
 *
 * @param needle   the data to search for (== comparison)
 * @param haystack the list
 *
 * @return `needle` if found, NULL otherwise
 */
void *xlinpm_list_find_ptr(const xlinpm_list_t *haystack, const void *needle);

/**
 * @brief Find a string in a list.
 *
 * @param needle   the string to search for
 * @param haystack the list
 *
 * @return `needle` if found, NULL otherwise
 */
char *xlinpm_list_find_str(const xlinpm_list_t *haystack, const char *needle);


/**
 * @brief Check if two lists contain the same data, ignoring order.
 *
 * Lists are considered equal if they both contain the same data regardless
 * of order.
 *
 * @param left      the first list
 * @param right     the second list
 * @param fn        the comparison function
 *
 * @return 1 if the lists are equal, 0 if not equal, -1 on error.
 */
int xlinpm_list_cmp_unsorted(const xlinpm_list_t *left,
		const xlinpm_list_t *right, xlinpm_list_fn_cmp fn);

/**
 * @brief Find the differences between list `left` and list `right`
 *
 * The two lists must be sorted. Items only in list `left` are added to the
 * `onlyleft` list. Items only in list `right` are added to the `onlyright`
 * list.
 *
 * @param left      the first list
 * @param right     the second list
 * @param fn        the comparison function
 * @param onlyleft  pointer to the first result list
 * @param onlyright pointer to the second result list
 *
 */
void xlinpm_list_diff_sorted(const xlinpm_list_t *left, const xlinpm_list_t *right,
		xlinpm_list_fn_cmp fn, xlinpm_list_t **onlyleft, xlinpm_list_t **onlyright);

/**
 * @brief Find the items in list `lhs` that are not present in list `rhs`.
 *
 * @param lhs the first list
 * @param rhs the second list
 * @param fn  the comparison function
 *
 * @return a list containing all items in `lhs` not present in `rhs`
 */

xlinpm_list_t *xlinpm_list_diff(const xlinpm_list_t *lhs, const xlinpm_list_t *rhs, xlinpm_list_fn_cmp fn);

/**
 * @brief Copy a list and data into a standard C array of fixed length.
 * Note that the data elements are shallow copied so any contained pointers
 * will point to the original data.
 *
 * @param list the list to copy
 * @param n    the size of the list
 * @param size the size of each data element
 *
 * @return an array version of the original list, data copied as well
 */
void *xlinpm_list_to_array(const xlinpm_list_t *list, size_t n, size_t size);

/* End of xlinpm_list */
/** @} */

#ifdef __cplusplus
}
#endif
#endif /* XLINPM_LIST_H */
