Feature: Recording expenses

  Background:
    Given a budget is open with EUR 250.00 in "Checking" and a "Groceries" expense category

  Scenario: Record an expense against an account and category
    When I record an expense of "EUR 24.50" described as "Weekly shop"
    Then the Expenses view shows exactly one "Weekly shop" expense:
      | Account  | Category  | Amount    |
      | Checking | Groceries | EUR 24.50 |
    And the accounts view shows these balances:
      | Account  | Balance    |
      | Checking | EUR 225.50 |

  Scenario: A saved expense survives an application restart
    Given I have recorded and saved an expense of "EUR 24.50" described as "Weekly shop"
    When I reopen the saved budget in a fresh application instance
    Then the Expenses view shows exactly one "Weekly shop" expense:
      | Account  | Category  | Amount    |
      | Checking | Groceries | EUR 24.50 |
    And the accounts view shows these balances:
      | Account  | Balance    |
      | Checking | EUR 225.50 |

  Scenario: Cancel a draft expense
    Given I have drafted an expense of "EUR 24.50" described as "Weekly shop"
    When I cancel the draft expense
    Then the Expenses view contains no "Weekly shop" expense
    And the accounts view shows these balances:
      | Account  | Balance    |
      | Checking | EUR 250.00 |
