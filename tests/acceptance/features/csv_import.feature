Feature: Importing expenses from a statement

  Scenario: Import expenses using the default date, description and cost columns
    Given Checking holds EUR 100.00 and I have a Transport category
    And a CSV statement with these contents:
      """
      Booking date,Details,Debit
      2025-02-10,Train ticket,12.00
      2025-02-12,Bus ticket,3.50
      """
    When I import the statement as Transport expenses from Checking using ISO dates
    Then the Expenses view shows exactly these imported expenses:
      | Date        | Description  | Amount    | Category  | Account  |
      | 10 Feb 2025 | Train ticket | EUR 12.00 | Transport | Checking |
      | 12 Feb 2025 | Bus ticket   | EUR 3.50  | Transport | Checking |
    And the accounts view shows these balances:
      | Account  | Balance   |
      | Checking | EUR 84.50 |
