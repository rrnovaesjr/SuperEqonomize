Feature: Valuing a security holding

  Scenario: Value an existing holding using a newer quote
    Given I hold 10 shares of "Sample Fund" with a latest quote of "EUR 20.00"
    When I enter today's quote of "EUR 25.00" per share for "Sample Fund"
    Then the Securities view shows 10 shares of "Sample Fund" worth "EUR 250.00"
