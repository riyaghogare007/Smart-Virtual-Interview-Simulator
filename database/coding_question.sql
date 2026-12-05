
USE smart_interview_db;

CREATE TABLE IF NOT EXISTS coding_questions (
    question_id INT AUTO_INCREMENT PRIMARY KEY,
    title VARCHAR(200) NOT NULL,
    description TEXT NOT NULL,
    difficulty ENUM('Easy', 'Medium', 'Hard') NOT NULL,
    sample_input TEXT,
    sample_output TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

INSERT INTO coding_questions
(title, description, difficulty, sample_input, sample_output)
VALUES
(
    'Two Sum',
    'Given an array of integers and a target value, find the indices of two numbers whose sum equals the target.',
    'Easy',
    'nums = [2, 7, 11, 15], target = 9',
    '[0, 1]'
),
(
    'Reverse a String',
    'Write a program to reverse the given string.',
    'Easy',
    'hello',
    'olleh'
),
(
    'Palindrome Number',
    'Determine whether the given integer reads the same forward and backward.',
    'Easy',
    '121',
    'true'
),
(
    'Find the Missing Number',
    'An array contains distinct numbers from 0 to n with one number missing. Find the missing number.',
    'Medium',
    'nums = [3, 0, 1]',
    '2'
),
(
    'Maximum Subarray',
    'Find the contiguous subarray with the largest possible sum.',
    'Medium',
    'nums = [-2, 1, -3, 4, -1, 2, 1, -5, 4]',
    '6'
),
(
    'Longest Substring Without Repeating Characters',
    'Find the length of the longest substring that contains no repeated characters.',
    'Hard',
    's = "abcabcbb"',
    '3'
);
SELECT * FROM coding_questions;


INSERT INTO coding_questions
(title, description, difficulty, sample_input, sample_output)
VALUES

-- =====================================
-- 17 ADDITIONAL EASY QUESTIONS
-- =====================================

('Find Largest Element',
 'Find the largest element in an integer array.',
 'Easy', '[10, 25, 7, 40, 15]', '40'),

('Factorial of a Number',
 'Calculate the factorial of a given non-negative integer.',
 'Easy', '5', '120'),

('Check Prime Number',
 'Determine whether a given number is prime.',
 'Easy', '7', 'true'),

('Fibonacci Series',
 'Print the first N numbers in the Fibonacci sequence.',
 'Easy', '6', '0 1 1 2 3 5'),

('Even or Odd',
 'Check whether a given integer is even or odd.',
 'Easy', '8', 'Even'),

('Sum of Digits',
 'Calculate the sum of all digits of a given integer.',
 'Easy', '1234', '10'),

('Count Vowels',
 'Count the number of vowels in a given string.',
 'Easy', 'education', '5'),

('Largest of Three Numbers',
 'Find the largest among three given integers.',
 'Easy', '10 25 15', '25'),

('Leap Year',
 'Check whether a given year is a leap year.',
 'Easy', '2024', 'true'),

('Swap Two Numbers',
 'Swap two integers and display the resulting values.',
 'Easy', '5 10', '10 5'),

('Linear Search',
 'Find the position of a target element in an array. Use zero-based indexing.',
 'Easy', '[4, 8, 2, 9], target = 2', '2'),

('Second Largest Element',
 'Find the second largest distinct element in an array.',
 'Easy', '[10, 5, 20, 8]', '10'),

('Remove Spaces',
 'Remove all spaces from a given string.',
 'Easy', 'hello world', 'helloworld'),

('Count Words',
 'Count the number of words in a sentence.',
 'Easy', 'I love programming', '3'),

('Armstrong Number',
 'Check whether a three-digit number is an Armstrong number.',
 'Easy', '153', 'true'),

('Greatest Common Divisor',
 'Find the greatest common divisor of two positive integers.',
 'Easy', '12 18', '6'),

('Sum of Array Elements',
 'Calculate the sum of all elements in an integer array.',
 'Easy', '[1, 2, 3, 4, 5]', '15'),

-- =====================================
-- 18 ADDITIONAL MEDIUM QUESTIONS
-- =====================================

('Binary Search',
 'Find the target element in a sorted array using binary search. Return its zero-based index or -1 if absent.',
 'Medium', '[1, 3, 5, 7, 9], target = 7', '3'),

('Merge Two Sorted Arrays',
 'Merge two sorted arrays into one sorted array.',
 'Medium', '[1, 3, 5] and [2, 4, 6]', '[1, 2, 3, 4, 5, 6]'),

('Rotate Array',
 'Rotate an array to the right by K positions.',
 'Medium', '[1, 2, 3, 4, 5], k = 2', '[4, 5, 1, 2, 3]'),

('Check Anagram',
 'Determine whether two strings are anagrams of each other.',
 'Medium', 'listen, silent', 'true'),

('First Non-Repeating Character',
 'Find the first character in a string that occurs only once.',
 'Medium', 'swiss', 'w'),

('Valid Parentheses',
 'Check whether brackets in a string are correctly balanced and nested.',
 'Medium', '({[]})', 'true'),

('Majority Element',
 'Find the element that appears more than n/2 times in an array. Assume it exists.',
 'Medium', '[2, 2, 1, 2, 3, 2, 2]', '2'),

('Product Except Self',
 'For each array position, calculate the product of all other elements without using division.',
 'Medium', '[1, 2, 3, 4]', '[24, 12, 8, 6]'),

('Sort Colors',
 'Sort an array containing only 0, 1, and 2 in ascending order.',
 'Medium', '[2, 0, 2, 1, 1, 0]', '[0, 0, 1, 1, 2, 2]'),

('Subarray Sum Equals K',
 'Count the number of contiguous subarrays whose sum equals K.',
 'Medium', '[1, 1, 1], k = 2', '2'),

('Longest Consecutive Sequence',
 'Find the length of the longest sequence of consecutive integers in an unsorted array.',
 'Medium', '[100, 4, 200, 1, 3, 2]', '4'),

('Matrix Diagonal Sum',
 'Calculate the sum of the primary diagonal of a square matrix.',
 'Medium', '[[1,2,3],[4,5,6],[7,8,9]]', '15'),

('Group Anagrams',
 'Group words that contain the same characters into separate groups.',
 'Medium', '["eat","tea","tan","ate","nat","bat"]', '[["eat","tea","ate"],["tan","nat"],["bat"]]'),

('Min Stack',
 'Design a stack that supports push, pop, top, and retrieving the minimum element in constant time.',
 'Medium', 'push(3), push(2), getMin()', '2'),

('Linked List Cycle',
 'Determine whether a singly linked list contains a cycle.',
 'Medium', '1 -> 2 -> 3 -> 2 (cycle)', 'true'),

('Kth Largest Element',
 'Find the Kth largest element in an unsorted array.',
 'Medium', '[3, 2, 1, 5, 6, 4], k = 2', '5'),

('Coin Change',
 'Find the minimum number of coins needed to make a given amount. Return -1 if impossible.',
 'Medium', 'coins = [1, 2, 5], amount = 11', '3'),

('Longest Palindromic Substring',
 'Find the longest substring that reads the same forward and backward.',
 'Medium', 'babad', 'bab'),

-- =====================================
-- 9 ADDITIONAL HARD QUESTIONS
-- =====================================

('Median of Two Sorted Arrays',
 'Find the median of two sorted arrays. Aim for logarithmic time complexity.',
 'Hard', '[1, 3] and [2]', '2'),

('Trapping Rain Water',
 'Calculate how much rainwater can be trapped between elevation bars.',
 'Hard', '[0,1,0,2,1,0,1,3,2,1,2,1]', '6'),

('Word Ladder',
 'Find the shortest transformation sequence length from a start word to an end word, changing one character at a time using a supplied dictionary.',
 'Hard', 'hit, cog, [hot, dot, dog, lot, log, cog]', '5'),

('N Queens',
 'Place N queens on an N x N chessboard so that no two queens attack each other. Return the number of valid arrangements.',
 'Hard', '4', '2'),

('Edit Distance',
 'Find the minimum number of insertions, deletions, and replacements needed to convert one string into another.',
 'Hard', 'horse, ros', '3'),

('Dijkstra Shortest Path',
 'Find shortest distances from a source vertex to all vertices in a weighted graph with non-negative edge weights.',
 'Hard', '5 vertices, edges: 0-1:4, 0-2:1, 2-1:2, 1-3:1, 2-3:5, 3-4:3; source = 0', '[0, 3, 1, 4, 7]'),

('LRU Cache',
 'Design a least recently used cache supporting get and put operations in constant time.',
 'Hard', 'capacity = 2; put(1,1), put(2,2), get(1), put(3,3), get(2)', '1, -1'),

('Largest Rectangle in Histogram',
 'Find the largest rectangular area that can be formed in a histogram.',
 'Hard', '[2, 1, 5, 6, 2, 3]', '10'),

('Serialize and Deserialize Binary Tree',
 'Design algorithms to serialize a binary tree into a string and reconstruct the original tree from that string.',
 'Hard', '[1, 2, 3, null, null, 4, 5]', '[1, 2, 3, null, null, 4, 5]');

-- =====================================
-- VERIFY QUESTION COUNT
-- =====================================

SELECT
    difficulty,
    COUNT(*) AS total_questions
FROM coding_questions
GROUP BY difficulty;

SELECT COUNT(*) AS total_questions
FROM coding_questions;

