Feature: Confirming a scheduled expense

  Scenario: Post a due expense after confirming it
    Given Checking holds EUR 100.00 and a monthly Internet expense of EUR 25.00 is due today in Utilities
    When I confirm the due Internet expense
    Then exactly one Internet expense is posted to Utilities for today's date
    And the accounts view shows these balances:
      | Account  | Balance   |
      | Checking | EUR 75.00 |
