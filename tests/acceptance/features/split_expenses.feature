Feature: Categorizing a single payment

  Scenario: Split a payment between two categories
    Given Checking holds EUR 100.00 and I have Groceries and Household categories
    When I split a "EUR 30.00" payment from Checking into these expenses:
      | Description       | Category  | Amount    |
      | Fresh produce     | Groceries | EUR 20.00 |
      | Cleaning supplies | Household | EUR 10.00 |
    Then the Expenses view shows both split items with their categories and amounts
    And the accounts view shows these balances:
      | Account  | Balance   |
      | Checking | EUR 70.00 |
